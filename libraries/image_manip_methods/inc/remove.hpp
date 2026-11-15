#ifndef IMAGE_MANIP_METHODS_REMOVE
#define IMAGE_MANIP_METHODS_REMOVE

#include <string>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>

namespace image_manip {
    class ImageLoader {
        public:
            static cv::Mat readImageFromPath(const std::string &path, cv::ImreadModes mode);
            static std::string addSuffixToPathWithFileExtension(const std::string &path, const std::string &suffix);
    };

    class MaskExtractor {
        private:
            template<typename Transform>
            cv::Mat transformAndSave(const std::string &path_img_from, const std::string &suffix, cv::ImreadModes mode, Transform&& transform) {
                cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, mode);

                if (from_img.empty()) {
                    std::cerr << "Could not read image:" << path_img_from << std::endl;
                    return cv::Mat{};
                }

                cv::Mat result = transform(from_img);

                const std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
                if (!cv::imwrite(newpath, result)) {
                    std::cerr << "Couldn't write image: " << newpath << '\n';
                    return cv::Mat{};
                };

                return result;
            }
        public:
            cv::Mat remove(const cv::Mat &from_img, const cv::Mat &subtract_img, const std::string &out_file_name);

            cv::Mat combine(const cv::Mat &from_img, const cv::Mat &subtract_img, const std::string &out_file_name);

            cv::Mat laplace(const cv::Mat &from_img, const std::string &out_file_name);

            cv::Mat threshold(const cv::Mat &from_img, const std::string &out_file_name);

            cv::Mat opening(const cv::Mat &from_img, const std::string &out_file_name);

            cv::Mat hsv_color_separate(const cv::Mat &from_img, const std::vector<cv::Scalar> &bounds, const std::string &out_file_name);

            std::vector<std::vector<cv::Point>> generate_outline(const cv::Mat &mask, const cv::Mat &dilation_kernel, const cv::Mat &morph_kernel,
                cv::MorphTypes morphtype, cv::RetrievalModes contour_mode, cv::ContourApproximationModes contour_method,
                size_t min_contour_point_count, const std::string &out_file_name);
    };
}

#endif
