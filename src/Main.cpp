#include <iostream>
#include <chrono>
#include <thread>
#include <fstream>
#include <sstream>
#include <map>
#include "Database.hpp"
#include "Hasher.hpp"
#include "FileScanner.hpp"
#include "Alert.hpp"
#include <filesystem>
#include <ctime>
#include <vector>

#ifndef FMPP_VERSION
#define FMPP_VERSION "1.0" // Default version if not set by CMake
#endif

namespace fs = std::filesystem;

// Forward declarations for version functions
std::string get_version_string();
std::string get_commit_string();
std::string get_build_date_string();

// Function to read version from build/version.txt at runtime
// This allows us to get the git-based version without compile-time complexity
std::string get_version_string() {
    // Try compile-time version first (for release builds)
    #ifdef FMPP_VERSION_STRING
        if (std::string(FMPP_VERSION_STRING) != "v0.0.0-unknown" &&
            std::string(FMPP_VERSION_STRING) != "") {
            return FMPP_VERSION_STRING;
        }
    #endif

    // Fall back to reading version.txt at runtime (for dev builds)
    std::ifstream version_file("build/version.txt");
    if (version_file.is_open()) {
        std::string line;
        while (std::getline(version_file, line)) {
            if (line.find("FMPP_VERSION=") == 0) {
                return line.substr(13); // Skip "FMPP_VERSION="
            }
        }
        version_file.close();
    }

    // Ultimate fallback
    return "v0.0.0-unknown";
}

std::string get_commit_string() {
    // Try compile-time commit first
    #ifdef FMPP_VERSION_COMMIT
        if (std::string(FMPP_VERSION_COMMIT) != "unknown" &&
            std::string(FMPP_VERSION_COMMIT) != "") {
            return FMPP_VERSION_COMMIT;
        }
    #endif

    // Fall back to reading version.txt at runtime
    std::ifstream version_file("build/version.txt");
    if (version_file.is_open()) {
        std::string line;
        while (std::getline(version_file, line)) {
            if (line.find("FMPP_COMMIT=") == 0) {
                return line.substr(12); // Skip "FMPP_COMMIT="
            }
        }
        version_file.close();
    }

    return "unknown";
}

std::string get_build_date_string() {
    // Try compile-time build date first
    #ifdef FMPP_VERSION_BUILD_DATE
        if (std::string(FMPP_VERSION_BUILD_DATE) != "unknown" &&
            std::string(FMPP_VERSION_BUILD_DATE) != "") {
            return FMPP_VERSION_BUILD_DATE;
        }
    #endif

    // Fall back to reading version.txt at runtime
    std::ifstream version_file("build/version.txt");
    if (version_file.is_open()) {
        std::string line;
        while (std::getline(version_file, line)) {
            if (line.find("FMPP_BUILD_DATE=") == 0) {
                return line.substr(16); // Skip "FMPP_BUILD_DATE="
            }
        }
        version_file.close();
    }

    return "unknown";
}

// Gets the last modified time of a file as a string.
std::string getLastModified(const std::string &filePath) {
    fs::file_time_type ftime = fs::last_write_time(filePath);
    auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
    std::time_t cftime = std::chrono::system_clock::to_time_t(sctp);
    return std::string(std::ctime(&cftime));
}

// Config struct holds configuration settings for the program.
struct Config {
    std::string dbPath = "fmpp.db";
    std::string monitorDir;
    std::vector<std::string> excludePatterns;
    int interval = 10;

    // Loads configuration settings from a file.
    void loadFromFile(const std::string &filePath) {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::cerr << "Warning: Could not open config file: " << filePath << ". Using defaults." << std::endl;
            return;
        }
        std::string line;
        while (std::getline(file, line)) {
            // Skip comments and empty lines
            if (line.empty() || line[0] == '#')
                continue;
            std::istringstream iss(line);
            std::string key, value;
            if (std::getline(iss, key, '=') && std::getline(iss, value)) {
                if (key == "db_path") {
                    dbPath = value;
                } else if (key == "monitor_dir") {
                    monitorDir = value;
                } else if (key == "exclude") {
                    std::istringstream valueStream(value);
                    std::string pattern;
                    while (std::getline(valueStream, pattern, ',')) {
                        if (!pattern.empty())
                            excludePatterns.push_back(pattern);
                    }
                } else if (key == "interval") {
                    interval = std::stoi(value);
                }
            }
        }
        file.close();
    }
};

// Initializes the database.
void initializeDatabase(Database &db) {
    if (db.init()) {
        // std::cout << "Database initialized successfully." << std::endl;
    } else {
        std::cerr << "Database initialization failed." << std::endl;
    }
}

// Scans a directory for file changes and updates the database.
void scanDirectory(Database &db, const std::string &directory, const std::vector<std::string> &excludePatterns) {
    auto files = FileScanner::scanDirectory(directory, excludePatterns);
    for (const auto &filePath : files) {
        std::string newHash = Hasher::computeSHA256(filePath);
        std::string lastModified = getLastModified(filePath);
        std::string storedHash;
        if (db.fileExists(filePath, storedHash)) {
            if (storedHash != newHash) {
                Alert::notifyChange(filePath);
                db.insertOrUpdateFile(filePath, newHash, lastModified);
            }
        } else {
            db.insertOrUpdateFile(filePath, newHash, lastModified);
        }
    }
    std::cout << "Scanning complete for directory: " << directory << std::endl;
}

// Checks the integrity of a file or directory.
void checkPath(Database &db, const std::string &path) {
    if (fs::is_regular_file(path)) {
        std::string newHash = Hasher::computeSHA256(path);
        std::string storedHash;
        if (db.fileExists(path, storedHash)) {
            if (storedHash != newHash) {
                std::cout << "File changed: " << path << std::endl;
            } else {
                std::cout << "File unchanged: " << path << std::endl;
            }
        } else {
            std::cout << "File not monitored: " << path << std::endl;
        }
    } else if (fs::is_directory(path)) {
        for (auto &p : fs::recursive_directory_iterator(path)) {
            if (fs::is_regular_file(p.path())) {
                checkPath(db, p.path().string());
            }
        }
    }
}

// Reports the current file records in the database.
void reportStatus(Database &db) {
    auto records = db.getAllRecords();
    if (records.empty()) {
        std::cout << "No records found in the database." << std::endl;
    } else {
        std::cout << "Current file records:" << std::endl;
        for (const auto &record : records) {
            std::cout << "Path: " << record.path << std::endl;
            std::cout << "Hash: " << record.hash << std::endl;
            std::cout << "Last Modified: " << record.last_modified << std::endl;
            std::cout << "----------------------------------------" << std::endl;
        }
    }
}

// Prints the help message.
void printHelp() {
    std::cout << "Usage: fmpp [OPTIONS] <command> [command-options]\n"
              << "File Monitoring and Protection Program\n\n"
              << "Options:\n"
              << "  --help              Display this help message and exit\n"
              << "  --version           Display version information and exit\n"
              << "  --config <file>     Specify a custom config file (default: /etc/fmpp/fmpp.conf)\n"
              << "  --db <file>         Override the database path from the config file\n\n"
              << "Commands:\n"
              << "  init                Initialize the database\n"
              << "  scan <directory> [--exclude <pattern>]...\n"
              << "                      Scan the given directory for file changes\n"
              << "  monitor [directory] [--exclude <pattern>]... [--interval <seconds>]\n"
              << "                      Continuously monitor a directory\n"
              << "  check <file_or_dir> Check the integrity of a file or directory\n"
              << "  report              Show current file records\n"
              << "  reset               Reset the database (drop and reinitialize)\n";
}

// Prints the version information.
void printVersion() {
    std::string version = get_version_string();
    std::string commit = get_commit_string();
    std::string build_date = get_build_date_string();

    std::cout << "fmpp version " << version;
    // Show additional build information for dev versions
    if (version.find("-dev+") != std::string::npos) {
        std::cout << "\n";
        std::cout << "Commit:     " << commit << "\n";
        std::cout << "Build Date: " << build_date << "\n";
    } else {
        std::cout << " (built from " << commit << ")\n";
    }
}

// Main function handles command-line arguments and executes the appropriate commands.
int main(int argc, char *argv[]) {
    Config config;
    std::string configFile = "/etc/fmpp/fmpp.conf";
    config.loadFromFile(configFile); // Load defaults from config file

    int argIndex = 1;

    // Check for --help or --version as the first argument
    if (argc > 1 && std::string(argv[1]) == "--help") {
        printHelp();
        return 0;
    }
    if (argc > 1 && std::string(argv[1]) == "--version") {
        printVersion();
        return 0;
    }

    // Parse --config if present
    if (argc > 2 && std::string(argv[1]) == "--config") {
        configFile = argv[2];
        config.loadFromFile(configFile);
        argIndex = 3;
    } else if (argc > 1 && std::string(argv[1]) == "--config") {
        std::cerr << "Missing config file path after --config" << std::endl;
        return 1;
    }

    // Parse --db if present, overriding config
    if (argIndex + 1 < argc && std::string(argv[argIndex]) == "--db") {
        config.dbPath = argv[argIndex + 1];
        argIndex += 2;
    }

    if (argIndex >= argc) {
        printHelp();
        return 1;
    }

    std::string command = argv[argIndex];
    Database db(config.dbPath);

    if (command == "init") {
        initializeDatabase(db);
    } else if (command == "scan") {
        if (argIndex + 1 >= argc) {
            std::cerr << "Please provide a directory to scan." << std::endl;
            return 1;
        }
        std::string directory = argv[argIndex + 1];
        std::vector<std::string> excludePatterns = config.excludePatterns;
        for (int i = argIndex + 2; i < argc; i += 2) {
            if (i + 1 < argc && std::string(argv[i]) == "--exclude") {
                excludePatterns.push_back(argv[i + 1]);
            } else {
                std::cerr << "Unknown option: " << argv[i] << std::endl;
                return 1;
            }
        }
        initializeDatabase(db);
        scanDirectory(db, directory, excludePatterns);
    } else if (command == "monitor") {
        std::string directory = config.monitorDir;
        std::vector<std::string> excludePatterns = config.excludePatterns;
        int interval = config.interval;
        if (argIndex + 1 < argc && argv[argIndex + 1][0] != '-') {
            directory = argv[argIndex + 1];
            argIndex++;
        }
        for (int i = argIndex + 1; i < argc;) {
            if (std::string(argv[i]) == "--exclude" && i + 1 < argc) {
                excludePatterns.push_back(argv[i + 1]);
                i += 2;
            } else if (std::string(argv[i]) == "--interval" && i + 1 < argc) {
                interval = std::stoi(argv[i + 1]);
                i += 2;
            } else {
                std::cerr << "Unknown option: " << argv[i] << std::endl;
                return 1;
            }
        }
        if (directory.empty()) {
            std::cerr << "Please provide a directory to monitor or set monitor_dir in config." << std::endl;
            return 1;
        }
        initializeDatabase(db);
        while (true) {
            scanDirectory(db, directory, excludePatterns);
            std::this_thread::sleep_for(std::chrono::seconds(interval));
        }
    } else if (command == "check") {
        if (argIndex + 1 >= argc) {
            std::cerr << "Please provide a file or directory to check." << std::endl;
            return 1;
        }
        std::string path = argv[argIndex + 1];
        initializeDatabase(db);
        checkPath(db, path);
    } else if (command == "report") {
        initializeDatabase(db);
        reportStatus(db);
    } else if (command == "reset") {
        if (db.reset()) {
            std::cout << "Database has been reset." << std::endl;
        } else {
            std::cerr << "Failed to reset the database." << std::endl;
        }
    } else {
        std::cerr << "Unknown command: " << command << std::endl;
        printHelp();
        return 1;
    }

    return 0;
}
