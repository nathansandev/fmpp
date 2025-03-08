#include "FileScanner.hpp"
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

std::vector<std::string> FileScanner::scanDirectory(const std::string &directory) {
    std::vector<std::string> files;
    for (auto &p : fs::recursive_directory_iterator(directory)) {
        if (fs::is_regular_file(p.path())) {
            files.push_back(p.path().string());
        }
    }
    return files;
}
