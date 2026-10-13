#ifndef IMAGE_MANIP_METHODS_REMOVE
#define IMAGE_MANIP_METHODS_REMOVE

#include <string>

namespace image_manip {
    class Remover {
        public:
            int remove(std::string path_img_from, std::string path_img_subtract, std::string suffix);
    };
}

#endif
