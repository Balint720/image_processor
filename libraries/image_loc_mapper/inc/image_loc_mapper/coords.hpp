#ifndef IMAGE_LOC_MAPPER_COORDS
#define IMAGE_LOC_MAPPER_COORDS

#include <opencv2/opencv.hpp>

namespace image_mapper {
    struct WorldCoordinates {
        private:
            cv::Vec3d pos_;
            cv::Vec3d rot_;
            
        public:
            double X() const {return pos_[0];}
            double Y() const {return pos_[1];}
            double Z() const {return pos_[2];}
            cv::Vec3d Pos() const {return pos_;}

            double Pitch() const {return rot_[1];}     // r_y
            double Yaw() const {return rot_[2];}       // r_z
            double Roll() const {return rot_[0];}      // r_x
            
            WorldCoordinates() : pos_(cv::Vec3d()), rot_(cv::Vec3d()) {}
            WorldCoordinates(double x, double y, double z) : pos_(cv::Vec3d(x,y,z)), rot_(cv::Vec3d()) {}
            WorldCoordinates(double x, double y, double z, double pitch, double yaw) : pos_(cv::Vec3d(x,y,z)), rot_(cv::Vec3d(0, pitch, yaw)) {}
    };
}


#endif