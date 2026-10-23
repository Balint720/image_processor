add_library(machine_learning_utils INTERFACE)

target_sources(machine_learning_utils
    INTERFACE
        FILE_SET HEADERS
        BASE_DIRS
            inc
        FILES
            inc/machine_learning_utils/ultralytics_label_writer.hpp
)
