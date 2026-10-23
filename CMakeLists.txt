cmake_minimum_required(VERSION 3.23.0)
project(image_processor VERSION 0.1.0 LANGUAGES C CXX)

add_subdirectory(libraries)

add_executable(image_processor main.cpp)

target_link_libraries(image_processor
    PRIVATE
        image_manip_methods
        image_loc_mapper
        machine_learning_utils)