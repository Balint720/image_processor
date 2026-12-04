#include <iostream>
#include "mask_extractor.hpp"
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

bool hasSuffix(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size() &&
        value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

bool isHitboxImageStem(std::string_view stem) {
    constexpr std::string_view hitbox_tag = "_hitbox";
    const std::size_t hitbox_position = stem.find(hitbox_tag);
    if (hitbox_position == std::string_view::npos) {
        return false;
    }

    const std::string_view frame_suffix = stem.substr(hitbox_position + hitbox_tag.size());
    if (frame_suffix.empty()) {
        return true;
    }
    if (frame_suffix.front() != '_' || frame_suffix.size() == 1) {
        return false;
    }

    for (const char digit : frame_suffix.substr(1)) {
        if (digit < '0' || digit > '9') {
            return false;
        }
    }
    return true;
}

void getHitboxMasks(std::string_view folder_path) {
    image_manip::MaskExtractor remover {};
    constexpr std::string_view hitbox_tag = "_hitbox";

    for (const auto& entry : fs::directory_iterator(folder_path)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".png") {
            continue;
        }

        std::string hitbox_stem = entry.path().stem().string();
        const std::size_t hitbox_position = hitbox_stem.find(hitbox_tag);
        if (!isHitboxImageStem(hitbox_stem)) {
            continue;
        }

        std::string source_stem = hitbox_stem;
        source_stem.erase(hitbox_position, hitbox_tag.size());
        const fs::path source_path =
            entry.path().parent_path() / (source_stem + entry.path().extension().string());
        if (!fs::is_regular_file(source_path)) {
            std::cerr << "Could not find source image for hitbox: " << entry.path() << '\n';
            continue;
        }

        const cv::Mat hitbox_image = image_manip::ImageLoader::readImageFromPath(
            entry.path().string(),
            cv::IMREAD_COLOR);
        const cv::Mat source_image = image_manip::ImageLoader::readImageFromPath(
            source_path.string(),
            cv::IMREAD_COLOR);
        if (hitbox_image.empty() || source_image.empty()) {
            std::cerr << "Could not create mask for hitbox: " << entry.path() << '\n';
            continue;
        }

        remover.remove(
            hitbox_image,
            source_image,
            image_manip::ImageLoader::addSuffixToPathWithFileExtension(
                entry.path().string(),
                "_mask"));
    }
}

std::vector<std::vector<cv::Point>> drawOutline(std::string_view folder_path) {
    std::vector<std::vector<cv::Point>> contours {};
    contours.reserve(50);

    image_manip::MaskExtractor contourer {};
    machine_learning_utils::UltralyticsLabelWriter label_writer {};

    cv::Mat kernel1 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));
    cv::Mat kernel2 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(33, 33));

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
            kernel1,
            kernel2,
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
                    kernel1,
                    kernel2,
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

void hsvConversion(std::string_view folder_path) {
    image_manip::MaskExtractor mask_getter {};
    for (const auto &entry : std::filesystem::directory_iterator(folder_path)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".png" ||
            !hasSuffix(entry.path().stem().string(), "_mask")) {
            continue;
        }

        const cv::Mat body_mask = image_manip::ImageLoader::readImageFromPath(
                entry.path().string(),
                cv::IMREAD_COLOR);
        if (body_mask.empty()) {
            std::cerr << "Could not create head mask from body mask: " << entry.path() << '\n';
            continue;
        }

        mask_getter.hsv_color_separate(
            body_mask,
            image_manip::MaskExtractor::head_hsv_bounds,
            image_manip::ImageLoader::addSuffixToPathWithFileExtension(
                entry.path().string(),
                "_head"));
    }
}

void checkOutput(std::string_view folder_path) {
    std::vector<std::vector<cv::Point>> contours {};
    contours.reserve(50);

    image_manip::MaskExtractor combiner {};

    for (const auto& entry : std::filesystem::directory_iterator(folder_path)) {
        const std::string original_stem = entry.path().stem().string();
        constexpr std::string_view hitbox_suffix = "_hitbox";
        if (!entry.is_regular_file() ||
            entry.path().extension() != ".png" ||
            original_stem.find(hitbox_suffix) != std::string::npos) {
            continue;
        }

        const cv::Mat original = image_manip::ImageLoader::readImageFromPath(
            entry.path().string(),
            cv::IMREAD_COLOR);
        if (original.empty()) {
            std::cerr << "Could not read image: " << entry.path() << '\n';
            continue;
        }

        std::filesystem::path outline_path =
            entry.path().parent_path() /
            (original_stem + "_hitbox_mask_contour" + entry.path().extension().string());
        
        if (std::filesystem::exists(outline_path)) {
            const cv::Mat outline = image_manip::ImageLoader::readImageFromPath(
                outline_path.string(),
                cv::IMREAD_COLOR);
            if (outline.empty()) {
                std::cerr << "Could not read outline: " << outline_path << '\n';
            } else {
                combiner.combine(
                    original,
                    outline,
                    image_manip::ImageLoader::addSuffixToPathWithFileExtension(
                        entry.path().string(),
                        "_combined")
                );
            }
        }
    }
}

void testFunc(std::string_view folder_path) {
    image_manip::MaskExtractor tester {};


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

        const cv::Mat original = image_manip::ImageLoader::readImageFromPath(
            entry.path().string(),
            cv::IMREAD_COLOR);
        if (original.empty()) {
            std::cerr << "Could not read image: " << entry.path() << '\n';
            continue;
        }

        tester.canny_edge(
            original,
            50,
            200,
            5,
            entry.path().string()
        );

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
    
    // getHitboxMasks(folder_path_str);
    hsvConversion(folder_path_str);
    auto contours = drawOutline(folder_path_str);
    checkOutput(folder_path_str);
    
    // testFunc(folder_path_str);


    return 0;
}
