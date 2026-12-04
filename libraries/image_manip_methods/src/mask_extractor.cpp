/*
 * Remove one image from another, leaving only parts that are different
 */

 #define SHOWSTEPS
 
#include "mask_extractor.hpp"

#include <opencv2/highgui.hpp>
#include <opencv2/alphamat.hpp>

#include <iostream>
#include <string>
#include <utility>

static cv::RNG rng(12345);


namespace image_manip {
    const cv::Scalar MaskExtractor::outline_hsv_full_range_min(0, 60, 50);
    const cv::Scalar MaskExtractor::outline_hsv_full_range_max(179, 255, 255);
    const cv::Scalar MaskExtractor::outline_hsv_low_hue_min(0, 0, 50);
    const cv::Scalar MaskExtractor::outline_hsv_low_hue_max(10, 59, 255);
    const cv::Scalar MaskExtractor::outline_hsv_high_hue_min(170, 0, 50);
    const cv::Scalar MaskExtractor::outline_hsv_high_hue_max(179, 59, 255);
    const cv::Scalar MaskExtractor::outline_hsv_muted_min(0, 20, 0);
    const cv::Scalar MaskExtractor::outline_hsv_muted_max(179, 90, 100);
    const std::vector<cv::Scalar> MaskExtractor::outline_hsv_bounds{
        outline_hsv_full_range_min,
        outline_hsv_full_range_max,
        outline_hsv_low_hue_min,
        outline_hsv_low_hue_max,
        outline_hsv_high_hue_min,
        outline_hsv_high_hue_max,
        outline_hsv_muted_min,
        outline_hsv_muted_max
    };

    const cv::Scalar MaskExtractor::head_hsv_low_hue_min(0, 127, 127);
    const cv::Scalar MaskExtractor::head_hsv_low_hue_max(10, 255, 255);
    const cv::Scalar MaskExtractor::head_hsv_high_hue_min(170, 127, 127);
    const cv::Scalar MaskExtractor::head_hsv_high_hue_max(179, 255, 255);
    const std::vector<cv::Scalar> MaskExtractor::head_hsv_bounds{
        head_hsv_low_hue_min,
        head_hsv_low_hue_max,
        head_hsv_high_hue_min,
        head_hsv_high_hue_max
    };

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

    cv::Mat MaskExtractor::remove(const cv::Mat &from_img, const cv::Mat &subtract_img, const std::string &out_file_name) {
        cv::Mat result;
        cv::subtract(from_img, subtract_img, result);

#ifdef SHOWSTEPS
            cv::imwrite(out_file_name, result);
#endif
        return result;
    }

    cv::Mat MaskExtractor::combine(const cv::Mat &from_img, const cv::Mat &subtract_img, const std::string &out_file_name) {
        cv::Mat result;
        cv::bitwise_or(from_img, subtract_img, result);

#ifdef SHOWSTEPS
            cv::imwrite(out_file_name, result);
#endif

        return result;
    }

    cv::Mat MaskExtractor::and_img(const cv::Mat &from_img, const cv::Mat &filter_image, const std::string &out_file_name) {
        cv::Mat result;
        cv::bitwise_and(from_img, filter_image, result);

#ifdef SHOWSTEPS
            cv::imwrite(out_file_name, result);
#endif
        
        return result;
    }

    cv::Mat MaskExtractor::dilate_mask(const cv::Mat &mask, const cv::Mat &kernel, const std::string &out_file_name) {
        cv::Mat result;
        cv::dilate(mask, result, kernel);
#ifdef SHOWSTEPS
        cv::imwrite(out_file_name, result);
#endif
        return result;
    }

    cv::Mat MaskExtractor::fill_gaps(const cv::Mat &mask, cv::MorphTypes morphtype, const cv::Mat &kernel,
        const std::string &out_file_name) {
        cv::Mat result;
        cv::morphologyEx(mask, result, morphtype, kernel);
#ifdef SHOWSTEPS
        cv::imwrite(out_file_name, result);
#endif
        return result;
    }

    cv::Mat MaskExtractor::canny_edge(const cv::Mat &from_img, double low_threshold, double high_threshold, int aperture_size, const std::string &out_file_name) {
        cv::Mat result;

        cv::Canny(from_img, result, low_threshold, high_threshold, aperture_size);

#ifdef SHOWSTEPS
        cv::imwrite(ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_canny"), result);
#endif
        return result;
    }

    std::vector<std::vector<cv::Point>> MaskExtractor::find_contours(cv::Mat &mask, cv::RetrievalModes contour_mode,
        cv::ContourApproximationModes contour_method) {
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(mask, contours, contour_mode, contour_method);
        return contours;
    }

    std::vector<std::vector<cv::Point>> MaskExtractor::approximate_contours(
        const std::vector<std::vector<cv::Point>> &contours, size_t min_contour_point_count) {
        std::vector<std::vector<cv::Point>> outlines;

        outlines.reserve(contours.size());

        for (const auto& contour : contours) {
            std::vector<cv::Point> outline;
            cv::approxPolyDP(contour, outline, 0.005 * cv::arcLength(contour, true), true);

            if (outline.size() >= min_contour_point_count && cv::contourArea(outline) < 30000.0) {
                outlines.push_back(std::move(outline));
            }
        }

        return outlines;
    }

    void MaskExtractor::draw_outlines(const cv::Size &image_size,
        const std::vector<std::vector<cv::Point>> &outlines, const std::string &out_file_name) {
        cv::Mat result = cv::Mat::zeros(image_size, CV_8UC1);
        if (!outlines.empty()) {
            cv::drawContours(result, outlines, -1, cv::Scalar(255), 2);
        }
        cv::imwrite(out_file_name, result);
    }

    std::vector<std::vector<cv::Point>> MaskExtractor::generate_outline(const cv::Mat &mask, const cv::Mat &dilation_kernel, const cv::Mat &morph_kernel,
        cv::MorphTypes morphtype, cv::RetrievalModes contour_mode, cv::ContourApproximationModes contour_method,
        size_t min_contour_point_count, const std::string &out_file_name) {
        //cv::Mat filtered_mask = hsv_color_separate(mask, outline_hsv_bounds,
        //    ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_hsv_filtered"));

        //cv::Mat dilated_mask = dilate_mask(filtered_mask, dilation_kernel, ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_dilated"));
        
        cv::Mat canny_mask = canny_edge(mask, 50, 200, 3, ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_canny"));

        cv::Mat modified_mask = fill_gaps(canny_mask, morphtype, morph_kernel, ImageLoader::addSuffixToPathWithFileExtension(out_file_name, "_morphed"));

        std::vector<std::vector<cv::Point>> contours = find_contours(modified_mask, contour_mode, contour_method);

        std::vector<std::vector<cv::Point>> outlines = approximate_contours(contours, min_contour_point_count);

        draw_outlines(mask.size(), outlines, out_file_name);

        return outlines;
    }

    cv::Mat MaskExtractor::hsv_color_separate(const cv::Mat &from_img, const std::vector<cv::Scalar> &bounds, const std::string &out_file_name) {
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
        
        return result;
    }
}
