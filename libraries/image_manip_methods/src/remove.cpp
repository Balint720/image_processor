/*
 * Remove one image from another, leaving only parts that are different
 */
 
#include "remove.hpp"

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>

#include <iostream>
#include <string>


namespace image_manip {
    int Remover::remove(std::string path_img_from, std::string path_img_subtract, std::string suffix) {
        std::string cv_from_img_path = cv::samples::findFile(path_img_from);
        std::string cv_subtract_img_path = cv::samples::findFile(path_img_subtract);

        if (cv_from_img_path.empty() || cv_subtract_img_path.empty()) {
            std::cout << "Could not find one of the images" << std::endl;
            return 1;
        }

        cv::Mat from_img = cv::imread(cv_from_img_path, cv::IMREAD_COLOR);
        cv::Mat subtract_img = cv::imread(cv_subtract_img_path, cv::IMREAD_COLOR);

        if (from_img.empty() || subtract_img.empty()) {
            std::cout << "Could not read one of the images" << std::endl;
            return 1;
        }
        cv::Mat result;
        cv::subtract(from_img, subtract_img, result);

        std::string newpath;

        size_t dot_index = path_img_from.rfind('.');
        if (dot_index != std::string::npos) {
            newpath = path_img_from.substr(0, dot_index) + suffix + path_img_from.substr(dot_index);
        }
        else {
            newpath = path_img_from + suffix;
        }
        
        
        cv::imwrite(newpath, result);

        return 0;
    }
}

