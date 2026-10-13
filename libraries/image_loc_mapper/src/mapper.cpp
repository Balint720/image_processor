#include "image_loc_mapper/mapper.hpp"

#include "image_loc_mapper/cs2_camera.hpp"
#include <opencv2/opencv.hpp>
#include <vector>

namespace image_mapper {
    cv::Vec2d Mapper::posToImage(const WorldCoordinates &target_coords, const WorldCoordinates &origin_coords) {
        cv::Mat r_vec = getRvecFromSourceAngles(origin_coords.Pitch(), origin_coords.Yaw(), origin_coords.Roll());

        cv::Mat rotation;
        cv::Rodrigues(r_vec, rotation);
        cv::Mat camera_position = (cv::Mat_<double>(3, 1) <<
            origin_coords.X(), origin_coords.Y(), origin_coords.Z());
        cv::Mat t_vec = -(rotation * camera_position);

        std::vector<cv::Point3d> object_points{
            cv::Point3d(target_coords.X(), target_coords.Y(), target_coords.Z())
        };
        std::vector<cv::Point2d> image_points;
        cv::projectPoints(object_points, r_vec, t_vec, camera_, dist_coeffs_, image_points);

        return cv::Vec2d(image_points.front().x, image_points.front().y);
        
    }

    Mapper::Mapper() {
        camera_ = createCamMatrix();
        dist_coeffs_ = createDistCoeffs();
    }
}