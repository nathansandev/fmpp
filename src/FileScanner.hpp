#ifndef FILESCANNER_H
#define FILESCANNER_H

#include <string>
#include <vector>

class FileScanner {
public:
    static std::vector<std::string> scanDirectory(const std::string &directory, const std::vector<std::string> &excludePatterns = {});
};

#endif // FILESCANNER_H