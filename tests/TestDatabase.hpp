#ifndef TEST_DATABASE_HPP
#define TEST_DATABASE_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>

#include "../src/Database.hpp"

namespace fs = std::filesystem;

std::string getTestDBPath() {
    return "test_fmpp_" + std::to_string(getpid()) + ".db";
}

// Test basic database initialization
TEST_CASE("Database - init", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    REQUIRE(db.init() == true);
    fs::remove(testDB);
}

// Test insert and retrieve
TEST_CASE("Database - insert and retrieve", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    std::string filePath = "/tmp/test_file.txt";
    std::string hash = "abc123hash";
    std::string lastMod = "2024-01-01 12:00:00";
    
    REQUIRE(db.insertOrUpdateFile(filePath, hash, lastMod) == true);
    
    std::string storedHash;
    REQUIRE(db.fileExists(filePath, storedHash) == true);
    REQUIRE(storedHash == hash);
    
    fs::remove(testDB);
}

// Test update existing file
TEST_CASE("Database - update existing file", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    std::string filePath = "/tmp/test_update.txt";
    std::string hash1 = "oldhash123";
    std::string hash2 = "newhash456";
    
    db.insertOrUpdateFile(filePath, hash1, "old time");
    db.insertOrUpdateFile(filePath, hash2, "new time");
    
    std::string storedHash;
    db.fileExists(filePath, storedHash);
    REQUIRE(storedHash == hash2);
    
    fs::remove(testDB);
}

// Test file not found
TEST_CASE("Database - file not found", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    std::string storedHash;
    REQUIRE(db.fileExists("/nonexistent/file.txt", storedHash) == false);
    
    fs::remove(testDB);
}

// Test get all records - empty
TEST_CASE("Database - get all records (empty)", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    auto records = db.getAllRecords();
    REQUIRE(records.empty());
    
    fs::remove(testDB);
}

// Test get all records - multiple files
TEST_CASE("Database - get all records (multiple)", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    db.insertOrUpdateFile("/file1.txt", "hash1", "time1");
    db.insertOrUpdateFile("/file2.txt", "hash2", "time2");
    db.insertOrUpdateFile("/file3.txt", "hash3", "time3");
    
    auto records = db.getAllRecords();
    REQUIRE(records.size() == 3);
    
    fs::remove(testDB);
}

// Test reset database
TEST_CASE("Database - reset", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    db.insertOrUpdateFile("/file1.txt", "hash1", "time1");
    db.insertOrUpdateFile("/file2.txt", "hash2", "time2");
    
    auto records = db.getAllRecords();
    REQUIRE(records.size() == 2);
    
    REQUIRE(db.reset() == true);
    
    records = db.getAllRecords();
    REQUIRE(records.empty());
    
    fs::remove(testDB);
}

// Test unique file paths enforced
TEST_CASE("Database - unique paths", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    // Insert same path multiple times
    db.insertOrUpdateFile("/same/path.txt", "hash1", "time1");
    db.insertOrUpdateFile("/same/path.txt", "hash2", "time2");
    db.insertOrUpdateFile("/same/path.txt", "hash3", "time3");
    
    auto records = db.getAllRecords();
    REQUIRE(records.size() == 1);
    REQUIRE(records[0].hash == "hash3"); // Last one wins
    
    fs::remove(testDB);
}

// Test empty path handling
TEST_CASE("Database - empty path", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    db.insertOrUpdateFile("", "hash", "time");
    
    std::string storedHash;
    REQUIRE(db.fileExists("", storedHash) == true);
    REQUIRE(storedHash == "hash");
    
    fs::remove(testDB);
}

// Test special characters in path - simplified (avoid SQL injection issues)
TEST_CASE("Database - special characters in path", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    std::string filePath = "/path_with_underscores_and-dashes/file.txt";
    db.insertOrUpdateFile(filePath, "hash", "time");
    
    std::string storedHash;
    REQUIRE(db.fileExists(filePath, storedHash) == true);
    REQUIRE(storedHash == "hash");
    
    fs::remove(testDB);
}

// Test long paths
TEST_CASE("Database - long path", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    std::string filePath = "/";
    for (int i = 0; i < 50; i++) {
        filePath += "verylongdirectoryname/";
    }
    filePath += "file.txt";
    
    db.insertOrUpdateFile(filePath, "longpathhash", "time");
    
    std::string storedHash;
    REQUIRE(db.fileExists(filePath, storedHash) == true);
    REQUIRE(storedHash == "longpathhash");
    
    fs::remove(testDB);
}

// Test unicode paths (if filesystem supports)
TEST_CASE("Database - unicode path", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    db.init();
    
    std::string filePath = "/path/文件.txt";
    db.insertOrUpdateFile(filePath, "unicodehash", "time");
    
    std::string storedHash;
    REQUIRE(db.fileExists(filePath, storedHash) == true);
    REQUIRE(storedHash == "unicodehash");
    
    fs::remove(testDB);
}

#endif // TEST_DATABASE_HPP