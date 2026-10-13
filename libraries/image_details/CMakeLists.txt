add_library(image_details INTERFACE)

target_sources(image_details
    INTERFACE
        FILE_SET HEADERS
        BASE_DIRS
            inc
        FILES
            inc/image_details/classes.hpp)