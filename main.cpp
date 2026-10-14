#include <iostream>
#include "remove.hpp"
#include "image_loc_mapper/mapper.hpp"
#include <fstream>
#include <cstring>
#include <filesystem>

static constexpr size_t MAX_ARRAY_SIZE = 200;

static constexpr char kBasePath[] = "/home/ram/Projects/counter_strike_cv/solution/collection/image_processor/";

namespace fs = std::filesystem;

void getHitboxMasks(std::string_view folder_path) {
    std::vector<fs::directory_entry> file_entries;

    for (const auto& entry : std::filesystem::directory_iterator(folder_path)) {
        file_entries.push_back(entry);
    }

    std::sort(
        file_entries.begin(),
        file_entries.end(),
        [](const fs::directory_entry &a, const fs::directory_entry &b) {
            return a.path() < b.path();
        }
    );

    image_manip::MaskExtractor remover {};
    for (auto entry = file_entries.begin(); entry + 1 < file_entries.end(); entry += 2) {
        remover.remove((entry+1)->path(),entry->path(), "_mask");
    }
}

void applyLaplace(std::string_view folder_path) {
    std::vector<fs::directory_entry> file_entries;

    image_manip::MaskExtractor laplacer {};
    for (const auto &entry : std::filesystem::directory_iterator(folder_path)) {
        laplacer.laplace(entry.path(), "_laplaced");
    }
}

int main(int argc, char** argv){
    std::cout << "Hello, from image_processor!\n";

    char folder_path_str[MAX_ARRAY_SIZE + 1];
    
    if (argc < 2) {
        std::cout << "Please enter the folder path name: ";
        if (!std::cin.getline(folder_path_str, sizeof(folder_path_str))) {
            std::cerr << "Path is too long or could not be read.\n";
            return 1;
        }
    }
    else {
        if (std::strlen(argv[1]) >= sizeof(folder_path_str)) {
            std::cout << "Path too long!\n";
            return 1;
        }
        std::strcpy(folder_path_str, argv[1]);
    }

    std::cout << "Folder path: " << folder_path_str << std::endl;
    
    applyLaplace(folder_path_str);


    return 0;
}
