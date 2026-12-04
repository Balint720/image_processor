find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

add_library(image_manip_methods)

target_link_libraries(image_manip_methods
    PRIVATE
        ${OpenCV_LIBS}
        image_details
)

target_sources(image_manip_methods
    PRIVATE
        src/mask_extractor.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS
            inc
        FILES
            inc/mask_extractor.hpp
)