find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

add_library(image_loc_mapper)

target_link_libraries(image_loc_mapper
    PUBLIC
        ${OpenCV_LIBS}
        image_details)

target_sources(image_loc_mapper
    PRIVATE
        src/mapper.cpp
        src/cs2_camera.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS
            inc
        FILES
            inc/image_loc_mapper/mapper.hpp
            inc/image_loc_mapper/coords.hpp
            inc/image_loc_mapper/cs2_camera.hpp
)