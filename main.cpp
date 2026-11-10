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
        remover.remove(
            image_manip::ImageLoader::readImageFromPath(
                (entry+1)->path().string(),
                cv::IMREAD_COLOR),
            image_manip::ImageLoader::readImageFromPath(
                (entry)->path().string(),
                cv::IMREAD_COLOR),
            image_manip::ImageLoader::addSuffixToPathWithFileExtension(entry->path().string(), "_mask"));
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

        const auto image_contours = contourer.contour(
            image_manip::ImageLoader::readImageFromPath(
                entry.path().string(),
                cv::IMREAD_GRAYSCALE),
            image_manip::ImageLoader::addSuffixToPathWithFileExtension(entry.path().string(), "_contour"));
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

    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(11, 11));

    for (const auto& entry : std::filesystem::directory_iterator(folder_path)) {
        const std::string body_mask_stem = entry.path().stem().string();
        constexpr std::string_view mask_suffix = "_mask";
        if (!entry.is_regular_file() ||
            body_mask_stem.size() < mask_suffix.size() ||
            body_mask_stem.compare(
                body_mask_stem.size() - mask_suffix.size(),
                mask_suffix.size(),
                mask_suffix) != 0) {
            continue;
        }

        const cv::Mat body_mask = image_manip::ImageLoader::readImageFromPath(
            entry.path().string(),
            cv::IMREAD_COLOR);
        if (body_mask.empty()) {
            std::cerr << "Could not read body mask for outline: " << entry.path() << '\n';
            continue;
        }

        std::vector<std::vector<cv::Point>> label_contours;
        std::vector<int> labels;

        const auto body_contours = contourer.generate_outline(
            body_mask,
            kernel,
            cv::MORPH_CLOSE,
            cv::RETR_EXTERNAL,
            cv::CHAIN_APPROX_NONE,
            5,
            image_manip::ImageLoader::addSuffixToPathWithFileExtension(entry.path().string(), "_contour"));
        for (const auto& body_contour : body_contours) {
            contours.push_back(body_contour);
            label_contours.push_back(body_contour);
            labels.push_back(0);
        }

        const std::filesystem::path head_mask_path =
            entry.path().parent_path() /
            (body_mask_stem + "_head" + entry.path().extension().string());
        if (std::filesystem::exists(head_mask_path)) {
            const cv::Mat head_mask = image_manip::ImageLoader::readImageFromPath(
                head_mask_path.string(),
                cv::IMREAD_COLOR);
            if (head_mask.empty()) {
                std::cerr << "Could not read head mask for outline: " << head_mask_path << '\n';
            } else if (head_mask.size() != body_mask.size()) {
                std::cerr << "Head mask dimensions do not match body mask: " << head_mask_path << '\n';
            } else {
                const auto head_contours = contourer.generate_outline(
                    head_mask,
                    kernel,
                    cv::MORPH_CLOSE,
                    cv::RETR_EXTERNAL,
                    cv::CHAIN_APPROX_NONE,
                    4,
                    image_manip::ImageLoader::addSuffixToPathWithFileExtension(
                        head_mask_path.string(),
                        "_contour"));
                for (const auto& head_contour : head_contours) {
                    contours.push_back(head_contour);
                    label_contours.push_back(head_contour);
                    labels.push_back(1);
                }
            }
        }

        std::string label_stem = body_mask_stem.substr(
            0,
            body_mask_stem.size() - mask_suffix.size());
        constexpr std::string_view hitbox_tag = "_hitbox";
        const std::size_t hitbox_tag_position = label_stem.find(hitbox_tag);
        if (hitbox_tag_position != std::string::npos) {
            label_stem.erase(hitbox_tag_position, hitbox_tag.size());
        }
        const std::filesystem::path label_path = entry.path().parent_path() / (label_stem + ".txt");
        label_writer.write(
            label_path,
            labels,
            label_contours,
            body_mask.cols,
            body_mask.rows);
    }

    return contours;
}

void applyLaplace(std::string_view folder_path) {
    std::vector<fs::directory_entry> file_entries;

    image_manip::MaskExtractor laplacer {};
    for (const auto &entry : std::filesystem::directory_iterator(folder_path)) {
        laplacer.laplace(
            image_manip::ImageLoader::readImageFromPath(
                entry.path().string(),
                cv::IMREAD_COLOR),
             image_manip::ImageLoader::addSuffixToPathWithFileExtension(entry.path().string(), "_laplaced"));
    }
}

void hsvConversion(std::string_view folder_path) {
    std::vector<fs::directory_entry> file_entries;

    image_manip::MaskExtractor mask_getter {};
    for (const auto &entry : std::filesystem::directory_iterator(folder_path)) {
        if (entry.path().string().find("mask.") != std::string::npos) {
            mask_getter.hsv_color_separate(
            image_manip::ImageLoader::readImageFromPath(
                entry.path().string(),
                cv::IMREAD_COLOR),
            {
                cv::Scalar(0, 127, 127),
                cv::Scalar(10, 255, 255),
                cv::Scalar(170, 127, 127),
                cv::Scalar(179, 255, 255),
            },
             image_manip::ImageLoader::addSuffixToPathWithFileExtension(entry.path().string(), "_head"));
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
    //hsvConversion(folder_path_str);
    auto contours = drawOutline(folder_path_str);
    



    return 0;
}
