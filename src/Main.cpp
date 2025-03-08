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

// Helper function to get last modified time as a string
std::string getLastModified(const std::string &filePath) {
    std::filesystem::file_time_type ftime = std::filesystem::last_write_time(filePath);
    auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        ftime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now()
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

void scanDirectory(Database &db, const std::string &directory) {
    auto files = FileScanner::scanDirectory(directory);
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
    if (argc < 2) {
        std::cout << "Usage: fim <command> [options]" << std::endl;
        std::cout << "Commands:" << std::endl;
        std::cout << "  init                 Initialize the database" << std::endl;
        std::cout << "  scan <directory>     Scan the given directory for file changes" << std::endl;
        std::cout << "  monitor <directory>  Continuously monitor a directory (scans every 10 seconds)" << std::endl;
        std::cout << "  report               Show current file records" << std::endl;
        std::cout << "  reset                Reset the database (drop and reinitialize)" << std::endl;
        return 1;
    }
    
    std::string command = argv[1];
    Database db("fmpp.db"); // Database file

    if (command == "init") {
        initializeDatabase(db);
    } else if (command == "scan") {
        if (argc < 3) {
            std::cerr << "Please provide a directory to scan." << std::endl;
            return 1;
        }
        std::string directory = argv[2];
        initializeDatabase(db);
        scanDirectory(db, directory);
    } else if (command == "monitor") {
        if (argc < 3) {
            std::cerr << "Please provide a directory to monitor." << std::endl;
            return 1;
        }
        std::string directory = argv[2];
        initializeDatabase(db);
        while (true) {
            scanDirectory(db, directory);
            std::this_thread::sleep_for(std::chrono::seconds(10)); // scan every 10 seconds
        }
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
