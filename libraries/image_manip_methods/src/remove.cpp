/*
 * Remove one image from another, leaving only parts that are different
 */

 #define SHOWSTEPS
 
#include "remove.hpp"

#include <opencv2/highgui.hpp>
#include <opencv2/alphamat.hpp>

#include <iostream>
#include <string>

static cv::RNG rng(12345);


namespace image_manip {
    cv::Mat ImageLoader::readImageFromPath(const std::string &path, cv::ImreadModes mode) {
        std::string path_cv = cv::samples::findFile(path);
        if (path_cv != "") {
            cv::Mat image = cv::imread(path_cv, mode);
            if (image.data == NULL) {
                std::cerr << "Couldn't read image at " << path << '\n';
            }
            return image;
        }
        else {
            std::cerr << "Couldn't find file at " << path << '\n';
            return cv::Mat{};
        }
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

    int MaskExtractor::remove(const cv::Mat &from_img, const cv::Mat &subtract_img, const std::string &out_file_name) {
        cv::Mat result;
        cv::subtract(from_img, subtract_img, result);

        cv::imwrite(out_file_name, result);

        return 0;
    }

    std::vector<std::vector<cv::Point>> MaskExtractor::contour(const cv::Mat &from_img, const std::string &out_file_name) {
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

        cv::imwrite(out_file_name, result);
        
        return contours;
    }

    std::vector<cv::Point> MaskExtractor::generate_outline(const cv::Mat &mask, const cv::Mat &dilation_kernel,
        cv::MorphTypes morphtype, cv::RetrievalModes contour_mode, cv::ContourApproximationModes contour_method,
        const std::string &out_file_name) {
        // Expand nearby body parts
        cv::Mat dilated;

        cv::dilate(mask, dilated, dilation_kernel);
#ifdef SHOWSTEPS
        cv::imwrite(
            ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_dilated"),
            dilated);
#endif

        // Fill small gaps
        cv::morphologyEx(dilated, dilated, morphtype, dilation_kernel);
#ifdef SHOWSTEPS
        cv::imwrite(
            ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_gaps_filled"),
            dilated);
#endif

        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(dilated, contours, contour_mode, contour_method);

        if (contours.empty())
            return {};

        auto largest = std::max_element(
            contours.begin(),
            contours.end(),
            [](const auto& a, const auto& b)
            {
                return cv::contourArea(a) < cv::contourArea(b);
            });

        // Optional simplification
        std::vector<cv::Point> outline;
        cv::approxPolyDP(*largest, outline, 3.0, true);

        cv::Mat result = cv::Mat::zeros(mask.size(), CV_8UC1);

        cv::drawContours( result, std::vector<std::vector<cv::Point>>{outline}, 0, cv::Scalar(255), 2);

        cv::imwrite(out_file_name, result);

        return outline;
    }

    int MaskExtractor::laplace(const cv::Mat &from_img, const std::string &out_file_name) {
        cv::Mat result;
        cv::Laplacian(from_img, result, -1);
        cv::imwrite(out_file_name, result);

        return 0;
    }

    int MaskExtractor::threshold(const cv::Mat &from_img, const std::string &out_file_name) {
        cv::Mat result;

        cv::imwrite(out_file_name, result);

        return 0;
    }

    int MaskExtractor::opening(const cv::Mat &from_img, const std::string &out_file_name) {
        cv::Mat result;

        cv::imwrite(out_file_name, result);

        return 0;
    }

    int MaskExtractor::hsv_color_separate(const cv::Mat &from_img, const std::vector<cv::Scalar> &bounds, const std::string &out_file_name) {
        cv::Mat hsv;
        cv::cvtColor(from_img, hsv, cv::COLOR_BGR2HSV);

#ifdef SHOWSTEPS
        cv::imwrite(
            ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_conversion"),
            hsv);
#endif
        cv::Mat result = cv::Mat::zeros(hsv.size(), CV_8UC1);
        for (auto bound = bounds.begin(); bound != bounds.end() && bound+1 != bounds.end(); bound += 2) {
            cv::Mat current;
            cv::inRange(hsv, *bound, *(bound+1), current);
            cv::bitwise_or(result, current, result);
        }
        

        cv::imwrite(out_file_name, result);
        
        return 0;
    }
}

