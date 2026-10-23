#ifndef MACHINE_LEARNING_UTILS_ULTRALYTICS_LABEL_WRITER
#define MACHINE_LEARNING_UTILS_ULTRALYTICS_LABEL_WRITER

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

namespace machine_learning_utils {
    class UltralyticsLabelWriter {
        static constexpr size_t kCoordPrecisionInFile = 6;
        public:
            template <typename Point>
            void write(
                const std::filesystem::path& output_path,
                const std::vector<int>& labels,
                const std::vector<std::vector<Point>>& contours,
                int image_width,
                int image_height
            ) const {
                if (image_width <= 0 || image_height <= 0) {
                    throw std::invalid_argument("Image width and height must be positive.");
                }
                if (labels.size() != contours.size()) {
                    throw std::invalid_argument("Each contour must have exactly one class label.");
                }

                for (std::size_t index = 0; index < contours.size(); ++index) {
                    if (labels[index] < 0) {
                        throw std::invalid_argument("Class IDs must be non-negative.");
                    }
                    if (contours[index].size() < 3) {
                        throw std::invalid_argument("Each segmentation contour must contain at least three points.");
                    }

                    for (const auto& point : contours[index]) {
                        const double x = static_cast<double>(point.x);
                        const double y = static_cast<double>(point.y);
                        if (!std::isfinite(x) || !std::isfinite(y) ||
                            x < 0.0 || x > image_width || y < 0.0 || y > image_height) {
                            throw std::invalid_argument("Contour points must be finite and within the image dimensions.");
                        }
                    }
                }

                std::ofstream output(output_path);
                if (!output) {
                    throw std::runtime_error("Could not open YOLO label output file: " + output_path.string());
                }

                output << std::setprecision(kCoordPrecisionInFile);
                for (std::size_t index = 0; index < contours.size(); ++index) {
                    output << labels[index];
                    for (const auto& point : contours[index]) {
                        output << ' '
                               << static_cast<double>(point.x) / image_width
                               << ' '
                               << static_cast<double>(point.y) / image_height;
                    }
                    output << '\n';
                }

                output.close();
                if (!output) {
                    throw std::runtime_error("Failed while writing YOLO label output file: " + output_path.string());
                }
            }
    };
}

#endif
