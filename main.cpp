#include <iostream>
#include "remove.hpp"
#include "image_loc_mapper/mapper.hpp"
#include <fstream>
#include <cstring>
#include <filesystem>
#include <opencv2/imgcodecs.hpp>
#include <string_view>
#include "machine_learning_utils/ultralytics_label_writer.hpp"

static constexpr size_t MAX_ARRAY_SIZE = 200;

static constexpr char kBasePath[] = "/home/ram/Projects/counter_strike_cv/solution/collection/image_processor/";

namespace fs = std::filesystem;

void getHitboxMasks(std::string_view folder_path) {
    std::vector<fs::directory_entry> file_entries;

    for (const auto& entry : std::filesystem::directory_iterator(folder_path)) {
        file_entries.push_back(entry);
    }

    std::sort(
        file_entries.begin(),
        file_entries.end(),
        [](const fs::directory_entry &a, const fs::directory_entry &b) {
            return a.path() < b.path();
        }
    );

    image_manip::MaskExtractor remover {};
    for (auto entry = file_entries.begin(); entry + 1 < file_entries.end(); entry += 2) {
        remover.remove((entry+1)->path(),entry->path(), "_mask");
    }
}

std::vector<std::vector<std::vector<cv::Point>>> drawContours(std::string_view folder_path) {
    std::vector<std::vector<std::vector<cv::Point>>> contours {};
    contours.reserve(50);

    image_manip::MaskExtractor contourer {};
    machine_learning_utils::UltralyticsLabelWriter label_writer {};

    for (const auto& entry : std::filesystem::directory_iterator(folder_path)) {
        std::string label_stem = entry.path().stem().string();
        constexpr std::string_view mask_suffix = "_mask";
        if (label_stem.size() < mask_suffix.size() ||
            label_stem.compare(label_stem.size() - mask_suffix.size(), mask_suffix.size(), mask_suffix) != 0) {
            continue;
        }

        const auto image_contours = contourer.contour(entry.path().string(), "_contour");
        contours.push_back(image_contours);

        const cv::Mat source_image = cv::imread(entry.path().string(), cv::IMREAD_GRAYSCALE);
        if (source_image.empty()) {
            std::cerr << "Could not read mask image for YOLO labels: " << entry.path() << '\n';
            continue;
        }

        label_stem.resize(label_stem.size() - mask_suffix.size());
        const std::filesystem::path label_path =
            entry.path().parent_path() / (label_stem + ".txt");
        std::vector<std::vector<cv::Point>> label_contours;
        label_contours.reserve(image_contours.size());
        for (const auto& contour : image_contours) {
            if (contour.size() >= 3) {
                label_contours.push_back(contour);
            }
        }
        if (label_contours.size() != image_contours.size()) {
            std::cerr << "Skipped " << image_contours.size() - label_contours.size()
                      << " contour(s) with fewer than three points in " << entry.path() << '\n';
        }

        const std::vector<int> labels(label_contours.size(), 0);
        label_writer.write(
            label_path,
            labels,
            label_contours,
            source_image.cols,
            source_image.rows);
    }

    return contours;
}

std::vector<std::vector<cv::Point>> drawOutline(std::string_view folder_path) {
    std::vector<std::vector<cv::Point>> contours {};
    contours.reserve(50);

    image_manip::MaskExtractor contourer {};
    machine_learning_utils::UltralyticsLabelWriter label_writer {};

    for (const auto& entry : std::filesystem::directory_iterator(folder_path)) {
        std::string label_stem = entry.path().stem().string();
        constexpr std::string_view mask_suffix = "_mask";
        if (label_stem.size() < mask_suffix.size() ||
            label_stem.compare(label_stem.size() - mask_suffix.size(), mask_suffix.size(), mask_suffix) != 0) {
            continue;
        }

        const auto image_contours = contourer.generate_outline(entry.path().string(), "_contour");
        contours.push_back(image_contours);

        const cv::Mat source_image = cv::imread(entry.path().string(), cv::IMREAD_GRAYSCALE);
        if (source_image.empty()) {
            std::cerr << "Could not read mask image for YOLO labels: " << entry.path() << '\n';
            continue;
        }

        label_stem.resize(label_stem.size() - mask_suffix.size());
        const std::filesystem::path label_path = entry.path().parent_path() / (label_stem + ".txt");
        /*
        std::vector<std::vector<cv::Point>> label_contours;
        label_contours.reserve(image_contours.size());
        for (const auto& contour : image_contours) {
            if (contour.size() >= 3) {
                label_contours.push_back(contour);
            }
        }
        if (label_contours.size() != image_contours.size()) {
            std::cerr << "Skipped " << image_contours.size() - label_contours.size()
                      << " contour(s) with fewer than three points in " << entry.path() << '\n';
        }
        */
        const std::vector<int> labels(contours.size(), 0);
        label_writer.write(
            label_path,
            labels,
            contours,
            source_image.cols,
            source_image.rows);
    }

    return contours;
}

void applyLaplace(std::string_view folder_path) {
    std::vector<fs::directory_entry> file_entries;

    image_manip::MaskExtractor laplacer {};
    for (const auto &entry : std::filesystem::directory_iterator(folder_path)) {
        laplacer.laplace(entry.path(), "_laplaced");
    }
}

void getMaskDirectly(std::string_view folder_path) {
    std::vector<fs::directory_entry> file_entries;

    image_manip::MaskExtractor mask_getter {};
    for (const auto &entry : std::filesystem::directory_iterator(folder_path)) {
        if (entry.path().string().find("hitbox") != std::string::npos) {
            mask_getter.hsv_test(entry.path(), "_mask");
        }
    }
}

int main(int argc, char** argv){
    std::cout << "Hello, from image_processor!\n";

    char folder_path_str[MAX_ARRAY_SIZE + 1];
    
    if (argc < 2) {
        std::cout << "Please enter the folder path name: ";
        if (!std::cin.getline(folder_path_str, sizeof(folder_path_str))) {
            std::cerr << "Path is too long or could not be read.\n";
            return 1;
        }
    }
    else {
        if (std::strlen(argv[1]) >= sizeof(folder_path_str)) {
            std::cout << "Path too long!\n";
            return 1;
        }
        std::strcpy(folder_path_str, argv[1]);
    }

    std::cout << "Folder path: " << folder_path_str << std::endl;
    
    //getHitboxMasks(folder_path_str);
    auto contours = drawOutline(folder_path_str);



    return 0;
}
