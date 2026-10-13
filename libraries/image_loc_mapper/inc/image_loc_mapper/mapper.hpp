#ifndef IMAGE_LOC_MAPPER_MAPPER
#define IMAGE_LOC_MAPPER_MAPPER

#include "image_details/classes.hpp"
#include "image_loc_mapper/coords.hpp"

namespace image_mapper {
    class Mapper {
        private:
            cv::Mat camera_;
            cv::Mat dist_coeffs_;

        public:
            cv::Vec2d posToImage(const WorldCoordinates &target_coords, const WorldCoordinates &origin_coords = WorldCoordinates());

            Mapper();


    };
}



#endif
