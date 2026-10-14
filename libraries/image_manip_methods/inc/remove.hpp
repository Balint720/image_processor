#ifndef IMAGE_MANIP_METHODS_REMOVE
#define IMAGE_MANIP_METHODS_REMOVE

#include <string>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>

namespace image_manip {
    class ImageLoader {
        public:
            static cv::Mat readImageFromPath(const std::string &path, cv::ImreadModes mode);
            static std::string addSuffixToPathWithFileExtension(const std::string &path, const std::string &suffix);
    };

    class MaskExtractor {
        public:
            int remove(const std::string &path_img_from, const std::string &path_img_subtract, const std::string &suffix);

            int laplace(const std::string &path_img_from, const std::string &suffix);

            int threshold(const std::string &path_img_from, const std::string &suffix);

            int opening(const std::string &path_img_from, const std::string &suffix);
    };
}

#endif
