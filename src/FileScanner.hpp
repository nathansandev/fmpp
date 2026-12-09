#ifndef FILESCANNER_H
#define FILESCANNER_H

#include <string>
#include <vector>

struct ScannedFile {
    std::string path;
    bool excluded;
};

// FileScanner class provides functionality to scan directories and filter files based on exclude patterns.
class FileScanner {
  public:
    static std::vector<ScannedFile> scanDirectoryEntries(const std::string &directory, const std::vector<std::string> &excludePatterns = {});
    // Scans a directory and returns a list of files, excluding those matching the exclude patterns.
    static std::vector<std::string> scanDirectory(const std::string &directory, const std::vector<std::string> &excludePatterns = {});
};

#endif // FILESCANNER_H
