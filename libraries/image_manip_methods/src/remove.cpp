/*
 * Remove one image from another, leaving only parts that are different
 */
 
#include "remove.hpp"



#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <iostream>
#include <string>


namespace image_manip {
    cv::Mat ImageLoader::readImageFromPath(const std::string &path, cv::ImreadModes mode) {
        std::string path_cv = cv::samples::findFile(path);
        if (path_cv != "") {
            return cv::imread(path_cv, mode);
        }
        else return cv::Mat{};
    }

    std::string ImageLoader::addSuffixToPathWithFileExtension(const std::string &path, const std::string &suffix) {
        std::string newpath;
        size_t dot_index = path.rfind('.');
        if (dot_index != std::string::npos) {
            newpath = path.substr(0, dot_index) + suffix + path.substr(dot_index);
        }
        else {
            newpath = path + suffix;
        }
        return newpath;
    }

    int MaskExtractor::remove(const std::string &path_img_from, const std::string &path_img_subtract, const std::string &suffix) {
        cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, cv::IMREAD_COLOR);
        cv::Mat subtract_img = ImageLoader::readImageFromPath(path_img_subtract, cv::IMREAD_COLOR);

        if (from_img.empty() || subtract_img.empty()) {
            std::cout << "Could not read one of the images" << std::endl;
            return 1;
        }
        cv::Mat result;
        cv::subtract(from_img, subtract_img, result);

        std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
        cv::imwrite(newpath, result);

        return 0;
    }

    int MaskExtractor::laplace(const std::string &path_img_from, const std::string &suffix) {
        cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, cv::IMREAD_COLOR);

        if (from_img.empty()) {
            std::cout << "Could not read image" << std::endl;
            return 1;
        }

        cv::Mat result;
        cv::Laplacian(from_img, result, -1);

        std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
        cv::imwrite(newpath, result);

        return 0;
    }

    int MaskExtractor::threshold(const std::string &path_img_from, const std::string &suffix) {
        cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, cv::IMREAD_COLOR);

        if (from_img.empty()) {
            std::cout << "Could not read image" << std::endl;
            return 1;
        }
        
        cv::Mat result;

        std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
        cv::imwrite(newpath, result);

        return 0;
    }

    int MaskExtractor::opening(const std::string &path_img_from, const std::string &suffix) {
        cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, cv::IMREAD_COLOR);

        if (from_img.empty()) {
            std::cout << "Could not read image" << std::endl;
            return 1;
        }
        
        cv::Mat result;

        std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
        cv::imwrite(newpath, result);

        return 0;
    }
}

