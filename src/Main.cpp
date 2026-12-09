#include <iostream>
#include <chrono>
#include <thread>
#include <fstream>
#include <sstream>
#include "Database.hpp"
#include "Hasher.hpp"
#include "FileScanner.hpp"
#include "Alert.hpp"
#include "Config.hpp"
#include "Time.hpp"
#include <filesystem>
#include <ctime>
#include <vector>
#include <stdexcept>

#ifndef FMPP_VERSION
#define FMPP_VERSION "1.0" // Default version if not set by CMake
#endif

namespace fs = std::filesystem;

// Forward declarations for version functions
std::string get_version_string();
std::string get_commit_string();
std::string get_build_date_string();

int parsePositiveInterval(const std::string &value) {
    std::size_t parsed = 0;
    const int interval = std::stoi(value, &parsed);
    if (parsed != value.size() || interval < 1) {
        throw std::runtime_error("interval must be a positive integer number of seconds");
    }
    return interval;
}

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
    try {
        return formatUtcTimestamp(sctp);
    } catch (const std::exception &) {
        throw std::runtime_error("Could not format modification time for " + filePath);
    }
}

std::string absolutePath(const std::string &path) {
    return fs::absolute(path).lexically_normal().string();
}

// Initializes the database.
void initializeDatabase(Database &db) {
    if (!db.init()) throw std::runtime_error("Database initialization failed");
}

// Scans a directory for file changes and updates the database.
void scanDirectory(Database &db, const std::string &directory, const std::vector<std::string> &excludePatterns) {
    const std::string root = absolutePath(directory);
    const std::int64_t scanId = db.beginScan(root);
    const auto entries = FileScanner::scanDirectoryEntries(directory, excludePatterns);
    std::vector<std::string> seenPaths;
    seenPaths.reserve(entries.size());
    for (const auto &entry : entries) {
        seenPaths.push_back(entry.path);
        if (entry.excluded) {
            db.markPathSeen(scanId, entry.path);
            continue;
        }
        const std::string newHash = Hasher::computeSHA256(entry.path);
        const std::string lastModified = getLastModified(entry.path);
        const std::string event = db.observeFile(scanId, root, entry.path, newHash, lastModified);
        if (event == "modified") Alert::notifyChange(entry.path);
        else if (event == "added" || event == "reappeared") Alert::notifyEvent(event, entry.path);
    }

    for (const auto &path : db.completeScan(scanId, root, seenPaths)) Alert::notifyEvent("deleted", path);
    std::cout << "Scanning complete for directory: " << directory << std::endl;
}

// Checks the integrity of a file or directory.
void checkPath(Database &db, const std::string &path) {
    const std::string normalizedPath = absolutePath(path);
    if (!fs::exists(normalizedPath)) {
        FileRecord record;
        if (db.getFileRecord(normalizedPath, record) && !record.present) {
            std::cout << "File deleted: " << normalizedPath << std::endl;
            return;
        }
        throw std::runtime_error("Path does not exist: " + normalizedPath);
    }
    if (!fs::is_regular_file(normalizedPath) && !fs::is_directory(normalizedPath)) {
        throw std::runtime_error("Path is not a regular file or directory: " + normalizedPath);
    }
    if (fs::is_regular_file(normalizedPath)) {
        const std::string newHash = Hasher::computeSHA256(normalizedPath);
        FileRecord record;
        if (db.getFileRecord(normalizedPath, record)) {
            if (record.hash != newHash) {
                std::cout << "File changed: " << normalizedPath << std::endl;
            } else {
                std::cout << "File unchanged: " << normalizedPath << std::endl;
            }
        } else {
            std::cout << "File not monitored: " << normalizedPath << std::endl;
        }
    } else {
        for (const auto &p : fs::recursive_directory_iterator(normalizedPath)) {
            if (fs::is_regular_file(p.path())) {
                checkPath(db, p.path().string());
            }
        }
    }
}

void acceptPath(Database &db, const std::string &path, const std::vector<std::string> &excludePatterns) {
    const std::string normalizedPath = absolutePath(path);
    if (!fs::exists(normalizedPath)) throw std::runtime_error("Path does not exist: " + normalizedPath);
    if (!fs::is_regular_file(normalizedPath) && !fs::is_directory(normalizedPath)) {
        throw std::runtime_error("Path is not a regular file or directory: " + normalizedPath);
    }

    std::vector<std::string> paths;
    if (fs::is_regular_file(normalizedPath)) {
        paths.push_back(normalizedPath);
    } else {
        for (const auto &entry : FileScanner::scanDirectoryEntries(normalizedPath, excludePatterns)) {
            if (!entry.excluded) paths.push_back(entry.path);
        }
    }

    std::size_t accepted = 0;
    for (const auto &filePath : paths) {
        const std::string hash = Hasher::computeSHA256(filePath);
        if (db.acceptFile(filePath, hash, getLastModified(filePath))) ++accepted;
    }
    if (accepted == 0) throw std::runtime_error("No tracked files found to accept under " + normalizedPath);
    std::cout << "Accepted current hashes for " << accepted << " tracked file(s)." << std::endl;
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
            std::cout << "Status: " << (record.present ? "present" : "deleted") << std::endl;
            std::cout << "Baseline SHA-256: " << record.hash << std::endl;
            std::cout << "Observed SHA-256: " << record.observed_hash << std::endl;
            std::cout << "Last Modified (UTC): " << record.last_modified << std::endl;
            std::cout << "----------------------------------------" << std::endl;
        }
    }
}

void reportHistory(Database &db, const std::string &path) {
    const auto events = db.getEvents(path.empty() ? "" : absolutePath(path));
    if (events.empty()) {
        std::cout << "No history events found." << std::endl;
        return;
    }
    std::cout << "File history (newest first):" << std::endl;
    for (const auto &event : events) {
        std::cout << "Event: " << event.event_type << std::endl;
        std::cout << "Path: " << event.path << std::endl;
        std::cout << "Time (UTC): " << event.occurred_at << std::endl;
        if (!event.previous_hash.empty()) std::cout << "Previous SHA-256: " << event.previous_hash << std::endl;
        if (!event.current_hash.empty()) std::cout << "Current SHA-256: " << event.current_hash << std::endl;
        std::cout << "----------------------------------------" << std::endl;
    }
}

// Prints the help message.
void printHelp() {
    std::cout << "Usage: fmpp [--config <file>] [--db <file>] <command> [command-options]\n"
              << "File Monitoring and Protection Program\n\n"
              << "Options:\n"
              << "  --help              Display this help message and exit\n"
              << "  --version           Display version information and exit\n"
              << "  --config <file>     Use a config file instead of auto-discovery\n"
              << "  --db <file>         Override the database path from the config file\n\n"
              << "Commands:\n"
              << "  init                Initialize the database\n"
              << "  scan <directory> [--exclude <pattern>]...\n"
              << "                      Scan the given directory for file changes\n"
              << "  monitor [directory] [--exclude <pattern>]... [--interval <seconds>]\n"
              << "                      Continuously monitor a directory\n"
              << "  check <file_or_dir> Check the integrity of a file or directory\n"
              << "  accept <file_or_dir> Accept current hashes as the trusted baseline\n"
              << "  report              Show current file records and presence status\n"
              << "  history [file]      Show recorded file events\n"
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
int main(int argc, char *argv[]) try {
    Config config;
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
        const std::string configFile = argv[2];
        if (!config.loadFromFile(configFile)) {
            std::cerr << "Could not read config file: " << configFile << std::endl;
            return 1;
        }
        argIndex = 3;
    } else if (argc > 1 && std::string(argv[1]) == "--config") {
        std::cerr << "Missing config file path after --config" << std::endl;
        return 1;
    }

    if (argIndex == 1) {
        const std::string configFile = defaultConfigPath();
        if (!configFile.empty() && !config.loadFromFile(configFile)) {
            std::cerr << "Could not read config file: " << configFile << std::endl;
            return 1;
        }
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
                interval = parsePositiveInterval(argv[i + 1]);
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
    } else if (command == "accept") {
        if (argIndex + 1 >= argc) {
            std::cerr << "Please provide a file or directory whose current hashes should be accepted." << std::endl;
            return 1;
        }
        initializeDatabase(db);
        acceptPath(db, argv[argIndex + 1], config.excludePatterns);
    } else if (command == "report") {
        initializeDatabase(db);
        reportStatus(db);
    } else if (command == "history") {
        if (argIndex + 2 < argc) {
            std::cerr << "Usage: fmpp history [file]" << std::endl;
            return 1;
        }
        initializeDatabase(db);
        reportHistory(db, argIndex + 1 < argc ? argv[argIndex + 1] : "");
    } else if (command == "reset") {
        if (!db.reset()) throw std::runtime_error("Failed to reset the database");
        std::cout << "Database has been reset." << std::endl;
    } else {
        std::cerr << "Unknown command: " << command << std::endl;
        printHelp();
        return 1;
    }

    return 0;
} catch (const std::exception &error) {
    std::cerr << "fmpp: " << error.what() << std::endl;
    return 1;
}
