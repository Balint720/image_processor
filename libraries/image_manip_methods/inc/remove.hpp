#ifndef IMAGE_MANIP_METHODS_REMOVE
#define IMAGE_MANIP_METHODS_REMOVE

#include <string>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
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
            int transformAndSave(const std::string &path_img_from, const std::string &suffix, cv::ImreadModes mode, Transform&& transform) {
                cv::Mat from_img = ImageLoader::readImageFromPath(path_img_from, mode);

                if (from_img.empty()) {
                    std::cerr << "Could not read image:" << path_img_from << std::endl;
                    return 1;
                }

                cv::Mat result = transform(from_img);

                const std::string newpath = ImageLoader::addSuffixToPathWithFileExtension(path_img_from, suffix);
                if (!cv::imwrite(newpath, result)) {
                    std::cerr << "Couldn't write image: " << newpath << '\n';
                    return 1;
                };

                return 0;
            }
        public:
            int remove(const std::string &path_img_from, const std::string &path_img_subtract, const std::string &suffix);

            int laplace(const std::string &path_img_from, const std::string &suffix);

            int threshold(const std::string &path_img_from, const std::string &suffix);

            int opening(const std::string &path_img_from, const std::string &suffix);

            int hsv_test(const std::string &path_img_from, const std::string &suffix);

            std::vector<cv::Point> generate_outline(const std::string &path_img_from, const std::string &suffix);

            std::vector<std::vector<cv::Point>> contour(const std::string &path_img_from, const std::string &suffix);
    };
}

#endif
