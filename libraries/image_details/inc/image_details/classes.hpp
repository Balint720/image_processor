#ifndef IMAGE_DETAILS_CLASSES
#define IMAGE_DETAILS_CLASSES

namespace image_details {
    struct ImageCoordinates {
        public:
            double x;
            double y;

            ImageCoordinates() : x(0.0), y(0.0) {}
            ImageCoordinates(double x, double y) : x(x), y(y) {}
    };
}

#endif