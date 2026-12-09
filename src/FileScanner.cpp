#include "FileScanner.hpp"
#include <filesystem>
#include <vector>
#include <regex>
#include <algorithm>

namespace fs = std::filesystem;

// Converts a glob pattern to a regex pattern.
std::string globToRegex(const std::string &glob) {
    std::string regex = "^";
    for (char c : glob) {
        if (c == '*') {
            regex += ".*";
        } else if (c == '?') {
            regex += ".";
        } else if (std::string("\\.^$|()[]{}+").find(c) != std::string::npos) {
            regex += "\\";
            regex += c;
        } else {
            regex += c;
        }
    }
    regex += "$";
    return regex;
}

// Scans a directory and returns a list of files, excluding those matching the exclude patterns.
std::vector<ScannedFile> FileScanner::scanDirectoryEntries(const std::string &directory, const std::vector<std::string> &excludePatterns) {
    std::vector<std::regex> excludeRegexes;
    for (const auto &pattern : excludePatterns) {
        std::string regexPattern = globToRegex(pattern);
        excludeRegexes.emplace_back(regexPattern);
    }
    std::vector<ScannedFile> files;
    for (auto &p : fs::recursive_directory_iterator(directory)) {
        if (fs::is_regular_file(p.path())) {
            auto relPath = fs::relative(p.path(), directory).string();
            std::replace(relPath.begin(), relPath.end(), '\\', '/');
            bool excluded = false;
            for (const auto &regex : excludeRegexes) {
                if (std::regex_match(relPath, regex)) {
                    excluded = true;
                    break;
                }
            }
            files.push_back({fs::absolute(p.path()).lexically_normal().string(), excluded});
        }
    }
    return files;
}

std::vector<std::string> FileScanner::scanDirectory(const std::string &directory, const std::vector<std::string> &excludePatterns) {
    std::vector<std::string> files;
    for (const auto &entry : scanDirectoryEntries(directory, excludePatterns)) {
        if (!entry.excluded) files.push_back(entry.path);
    }
    return files;
}
