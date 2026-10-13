#pragma once

#include <opencv2/opencv.hpp>

namespace image_mapper {
    cv::Mat createCamMatrix(double fx = 960.0, double fy = 960.0, double cx = 1280.0, double cy = 720.0);
    cv::Mat createDistCoeffs();

    cv::Mat getRvecFromSourceAngles(float pitch, float yaw, float roll);
}