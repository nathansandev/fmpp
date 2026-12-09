#ifndef FMPP_CONFIG_HPP
#define FMPP_CONFIG_HPP

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef FMPP_SYSCONFDIR
#define FMPP_SYSCONFDIR "/etc"
#endif

struct Config {
    std::string dbPath = "fmpp.db";
    std::string monitorDir;
    std::vector<std::string> excludePatterns;
    int interval = 60;

    bool loadFromFile(const std::string &filePath) {
        std::ifstream file(filePath);
        if (!file.is_open()) return false;
        std::string line;
        while (std::getline(file, line)) {
            const auto first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos || line[first] == '#') continue;
            line = line.substr(first);
            std::istringstream iss(line);
            std::string key, value;
            if (!std::getline(iss, key, '=') || !std::getline(iss, value)) continue;

            const auto keyEnd = key.find_last_not_of(" \t");
            if (keyEnd != std::string::npos) key.erase(keyEnd + 1);
            const auto valueStart = value.find_first_not_of(" \t");
            value = valueStart == std::string::npos ? "" : value.substr(valueStart);
            const auto valueEnd = value.find_last_not_of(" \t\r");
            if (valueEnd != std::string::npos) value.erase(valueEnd + 1);

            if (key == "db_path") {
                dbPath = value;
            } else if (key == "monitor_dir") {
                monitorDir = value;
            } else if (key == "exclude") {
                std::istringstream values(value);
                std::string pattern;
                while (std::getline(values, pattern, ',')) {
                    const auto start = pattern.find_first_not_of(" \t");
                    const auto end = pattern.find_last_not_of(" \t");
                    if (start != std::string::npos) excludePatterns.push_back(pattern.substr(start, end - start + 1));
                }
            } else if (key == "interval") {
                std::size_t parsed = 0;
                const int parsedInterval = std::stoi(value, &parsed);
                if (parsed != value.size() || parsedInterval < 1) {
                    throw std::runtime_error("interval must be a positive integer number of seconds");
                }
                interval = parsedInterval;
            }
        }
        return true;
    }
};

inline std::string defaultConfigPath() {
    namespace fs = std::filesystem;
    const char *xdgConfigHome = std::getenv("XDG_CONFIG_HOME");
    if (xdgConfigHome && *xdgConfigHome) {
        const std::string userConfig = std::string(xdgConfigHome) + "/fmpp/fmpp.conf";
        if (fs::exists(userConfig)) return userConfig;
    }
    const char *home = std::getenv("HOME");
    if (home && *home) {
        const std::string userConfig = std::string(home) + "/.config/fmpp/fmpp.conf";
        if (fs::exists(userConfig)) return userConfig;
    }
    const std::string systemConfig = std::string(FMPP_SYSCONFDIR) + "/fmpp/fmpp.conf";
    if (fs::exists(systemConfig)) return systemConfig;
    return "";
}

#endif // FMPP_CONFIG_HPP
