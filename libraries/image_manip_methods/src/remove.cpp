/*
 * Remove one image from another, leaving only parts that are different
 */
 
#include "remove.hpp"



#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <iostream>
#include <string>

static cv::RNG rng(12345);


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

    std::vector<std::vector<cv::Point>> MaskExtractor::contour(const std::string &path_img_from, const std::string &suffix) {
        cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, cv::IMREAD_GRAYSCALE);

        if (from_img.empty()) {
            std::cout << "Could not read image" << std::endl;
            return std::vector<std::vector<cv::Point>>{};
        }

        cv::Mat result = cv::Mat::zeros(from_img.size(), CV_8UC1);;
        std::vector<std::vector<cv::Point>> contours;
        std::vector<cv::Vec4i> hierarchy;
        contours.reserve(50);
        hierarchy.reserve(50);
        cv::findContours(from_img, contours, hierarchy, cv::RETR_TREE, cv::CHAIN_APPROX_SIMPLE );

        for( size_t i = 0; i< contours.size(); i++ )
        {
            cv::Scalar color = cv::Scalar(rng.uniform(0, 256), rng.uniform(0,256), rng.uniform(0,256) );
            drawContours(result, contours, (int)i, color, 2, cv::LINE_8, hierarchy, 0 );
        }

        std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
        cv::imwrite(newpath, result);
        
        return contours;
    }

    int MaskExtractor::laplace(const std::string &path_img_from, const std::string &suffix) {
        return transformAndSave(path_img_from, suffix, cv::IMREAD_COLOR, [](const cv::Mat& input) {
            cv::Mat result;
            cv::Laplacian(input, result, -1);
            return result;
        });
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

    int MaskExtractor::hsv_test(const std::string &path_img_from, const std::string &suffix) {
        cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, cv::IMREAD_COLOR);

        if (from_img.empty()) {
            std::cout << "Could not read image" << std::endl;
            return 1;
        }

        cv::Mat hsv;
        cv::cvtColor(from_img, hsv, cv::COLOR_BGR2HSV);

        cv::Mat head_mask;
        cv::inRange(
            hsv,
            cv::Scalar(140, 100, 100),
            cv::Scalar(180, 255, 255),
            head_mask);

        std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
        cv::imwrite(newpath, head_mask);
        
        return 0;
    }
}

