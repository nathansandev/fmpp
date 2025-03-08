#include <iostream>
#include <chrono>
#include <thread>
#include "Database.hpp"
#include "Hasher.hpp"
#include "FileScanner.hpp"
#include "Alert.hpp"
#include <filesystem>
#include <ctime>
#include <vector>

namespace fs = std::filesystem;

std::string getLastModified(const std::string &filePath) {
    fs::file_time_type ftime = fs::last_write_time(filePath);
    auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now()
    );
    std::time_t cftime = std::chrono::system_clock::to_time_t(sctp);
    return std::string(std::ctime(&cftime));
}

void initializeDatabase(Database &db) {
    if (db.init()) {
        std::cout << "Database initialized successfully." << std::endl;
    } else {
        std::cerr << "Database initialization failed." << std::endl;
    }
}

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

void checkPath(Database &db, const std::string &path) {
    if (fs::is_regular_file(path)) {
        std::string newHash = Hasher::computeSHA256(path);
        std::string storedHash;
        if (db.fileExists(path, storedHash)) {
            if (storedHash != newHash) {
                std::cout << "File changed: " << path << std::endl;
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

int main(int argc, char* argv[]) {
    std::string dbPath = "fmpp.db";
    int argIndex = 1;

    if (argc > 2 && std::string(argv[1]) == "--db") {
        dbPath = argv[2];
        argIndex = 3;
    } else if (argc > 1 && std::string(argv[1]) == "--db") {
        std::cerr << "Missing database file after --db" << std::endl;
        return 1;
    }

    if (argIndex >= argc) {
        std::cout << "Usage: fim [--db <database_file>] <command> [options]" << std::endl;
        std::cout << "Commands:" << std::endl;
        std::cout << "  init                 Initialize the database" << std::endl;
        std::cout << "  scan <directory> [--exclude <pattern>]...   Scan the given directory for file changes, excluding patterns" << std::endl;
        std::cout << "  monitor <directory> [--exclude <pattern>]... [--interval <seconds>]  Continuously monitor a directory" << std::endl;
        std::cout << "  check <file_or_directory>    Check the integrity of a file or directory" << std::endl;
        std::cout << "  report               Show current file records" << std::endl;
        std::cout << "  reset                Reset the database (drop and reinitialize)" << std::endl;
        return 1;
    }

    std::string command = argv[argIndex];
    Database db(dbPath);

    if (command == "init") {
        initializeDatabase(db);
    } else if (command == "scan") {
        if (argIndex + 1 >= argc) {
            std::cerr << "Please provide a directory to scan." << std::endl;
            return 1;
        }
        std::string directory = argv[argIndex + 1];
        std::vector<std::string> excludePatterns;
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
        if (argIndex + 1 >= argc) {
            std::cerr << "Please provide a directory to monitor." << std::endl;
            return 1;
        }
        std::string directory = argv[argIndex + 1];
        std::vector<std::string> excludePatterns;
        int interval = 10;
        for (int i = argIndex + 2; i < argc; ) {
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
        return 1;
    }
    
    return 0;
}