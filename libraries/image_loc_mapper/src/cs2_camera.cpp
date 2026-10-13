#include "image_loc_mapper/cs2_camera.hpp"

#include <cmath>

namespace image_mapper {
    cv::Mat createCamMatrix(double fx, double fy, double cx, double cy) {
        return (cv::Mat_<double>(3,3) <<
            fx, 0, cx,
            0, fy, cy,
            0, 0, 1);
    }

    cv::Mat createDistCoeffs() {
        return cv::Mat::zeros(5, 1, CV_64F);
    }

    // Turn degrees into radians
    constexpr double deg2rad(double degrees) {
        return degrees * CV_PI / 180.0;
    }

    cv::Mat getRvecFromSourceAngles(float pitch, float yaw, float roll) {
        double p = deg2rad(pitch);
        double y = deg2rad(yaw);
        double r = deg2rad(roll);

        cv::Mat r_pitch = (cv::Mat_<double>(3, 3) <<
            cos(p),  0, sin(p),
            0,       1, 0,
            -sin(p), 0, cos(p));

        cv::Mat r_yaw = (cv::Mat_<double>(3, 3) <<
            cos(y), -sin(y), 0,
            sin(y),  cos(y), 0,
            0,       0,      1);

        cv::Mat r_roll = (cv::Mat_<double>(3, 3) <<
            1, 0,       0,
            0, cos(r), -sin(r),
            0, sin(r),  cos(r));

        cv::Mat r_source = r_yaw * r_pitch * r_roll;

        // Source:  X = Forward,    Y = Left,   Z = Up
        // OpenCV:  X = Right,      Y = Down,   Z = Forward
        cv::Mat t = (cv::Mat_<double>(3, 3) <<
            0, -1,  0,  // OpenCV X -> Source -Y
            0,  0, -1,  // OpenCV Y -> Source -Z
            1,  0,  0   // OpenCV Z -> Source X
        );

        // Rotation into opencv dimension
        cv::Mat r_opencv = t * r_source * t.t();

        // Turn rotation matrix into vector
        cv::Mat rvec;
        cv::Rodrigues(r_opencv, rvec);

        return rvec;
    }
}