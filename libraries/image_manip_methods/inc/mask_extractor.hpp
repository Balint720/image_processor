#ifndef IMAGE_MANIP_METHODS_REMOVE
#define IMAGE_MANIP_METHODS_REMOVE

#include <string>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <vector>

namespace image_manip {
    class ImageLoader {
        public:
            static cv::Mat readImageFromPath(const std::string &path, cv::ImreadModes mode);
            static std::string addSuffixToPathWithFileExtension(const std::string &path, const std::string &suffix);
    };

    class MaskExtractor {
        private:
            static const cv::Scalar outline_hsv_full_range_min;
            static const cv::Scalar outline_hsv_full_range_max;
            static const cv::Scalar outline_hsv_low_hue_min;
            static const cv::Scalar outline_hsv_low_hue_max;
            static const cv::Scalar outline_hsv_high_hue_min;
            static const cv::Scalar outline_hsv_high_hue_max;
            static const cv::Scalar outline_hsv_muted_min;
            static const cv::Scalar outline_hsv_muted_max;
            static const std::vector<cv::Scalar> outline_hsv_bounds;

            static const cv::Scalar head_hsv_low_hue_min;
            static const cv::Scalar head_hsv_low_hue_max;
            static const cv::Scalar head_hsv_high_hue_min;
            static const cv::Scalar head_hsv_high_hue_max;

            cv::Mat dilate_mask(const cv::Mat &mask, const cv::Mat &kernel, const std::string &out_file_name);

            cv::Mat fill_gaps(const cv::Mat &mask, cv::MorphTypes morphtype, const cv::Mat &kernel,
                const std::string &out_file_name);

            std::vector<std::vector<cv::Point>> find_contours(cv::Mat &mask, cv::RetrievalModes contour_mode,
                cv::ContourApproximationModes contour_method);

            std::vector<std::vector<cv::Point>> approximate_contours(
                const std::vector<std::vector<cv::Point>> &contours, size_t min_contour_point_count);

            void draw_outlines(const cv::Size &image_size, const std::vector<std::vector<cv::Point>> &outlines,
                const std::string &out_file_name);

        public:
            static const std::vector<cv::Scalar> head_hsv_bounds;

            cv::Mat remove(const cv::Mat &from_img, const cv::Mat &subtract_img, const std::string &out_file_name = std::string());

            cv::Mat combine(const cv::Mat &from_img, const cv::Mat &subtract_img, const std::string &out_file_name = std::string());

            cv::Mat and_img(const cv::Mat &from_img, const cv::Mat &filter_img, const std::string &out_file_name = std::string());

            cv::Mat hsv_color_separate(const cv::Mat &from_img, const std::vector<cv::Scalar> &bounds, const std::string &out_file_name = std::string());

            cv::Mat canny_edge(const cv::Mat &from_img, double low_threshold, double high_threshold, int aperture_size, const std::string &out_file_name);

            std::vector<std::vector<cv::Point>> generate_outline(const cv::Mat &mask, const cv::Mat &dilation_kernel, const cv::Mat &morph_kernel,
                cv::MorphTypes morphtype, cv::RetrievalModes contour_mode, cv::ContourApproximationModes contour_method,
                size_t min_contour_point_count, const std::string &out_file_name = std::string());
    };
}

#endif
