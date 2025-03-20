#ifndef FILESCANNER_H
#define FILESCANNER_H

#include <string>
#include <vector>

// FileScanner class provides functionality to scan directories and filter files based on exclude patterns.
class FileScanner {
  public:
    // Scans a directory and returns a list of files, excluding those matching the exclude patterns.
    static std::vector<std::string> scanDirectory(const std::string &directory, const std::vector<std::string> &excludePatterns = {});
};

#endif // FILESCANNER_H
