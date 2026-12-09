#ifndef TEST_DATABASE_HPP
#define TEST_DATABASE_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>
#include <unistd.h>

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

// Test ordinary special characters in stored paths.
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

TEST_CASE("Database - SQL-like paths are stored as data", "[Database]") {
    std::string testDB = getTestDBPath();
    Database db(testDB);
    REQUIRE(db.init());

    const std::string filePath = "/tmp/quote' ; DROP TABLE files; --.txt";
    REQUIRE(db.insertOrUpdateFile(filePath, "hash", "time"));
    std::string storedHash;
    REQUIRE(db.fileExists(filePath, storedHash));
    CHECK(storedHash == "hash");
    CHECK(db.getAllRecords().size() == 1);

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

TEST_CASE("Database - completed scans record modifications, deletions, and reappearance", "[Database][History]") {
    const std::string testDB = getTestDBPath();
    Database db(testDB);
    REQUIRE(db.init());
    const std::string root = fs::absolute("fmpp_scan_history_root").lexically_normal().string();
    const std::string path = (fs::path(root) / "file.txt").string();

    const auto firstScan = db.beginScan(root);
    CHECK(db.observeFile(firstScan, root, path, "hash-1", "time-1") == "tracked");
    CHECK(db.completeScan(firstScan, root, {path}).empty());

    const auto secondScan = db.beginScan(root);
    CHECK(db.observeFile(secondScan, root, path, "hash-2", "time-2") == "modified");
    CHECK(db.completeScan(secondScan, root, {path}).empty());
    FileRecord record;
    REQUIRE(db.getFileRecord(path, record));
    CHECK(record.hash == "hash-1");
    CHECK(record.observed_hash == "hash-2");

    REQUIRE(db.acceptFile(path, "hash-2", "time-2"));
    REQUIRE(db.getFileRecord(path, record));
    CHECK(record.hash == "hash-2");

    const auto thirdScan = db.beginScan(root);
    const auto deleted = db.completeScan(thirdScan, root, {});
    REQUIRE(deleted.size() == 1);
    CHECK(deleted.front() == path);
    REQUIRE(db.getFileRecord(path, record));
    CHECK_FALSE(record.present);

    const auto fourthScan = db.beginScan(root);
    CHECK(db.observeFile(fourthScan, root, path, "hash-3", "time-3") == "reappeared");
    CHECK(db.completeScan(fourthScan, root, {path}).empty());
    REQUIRE(db.getFileRecord(path, record));
    CHECK(record.hash == "hash-2");
    CHECK(record.observed_hash == "hash-3");
    CHECK(record.present);

    const auto events = db.getEvents(path);
    REQUIRE(events.size() == 5);
    CHECK(events[0].event_type == "reappeared");
    CHECK(events[1].event_type == "deleted");
    CHECK(events[2].event_type == "baseline_accepted");
    CHECK(events[3].event_type == "modified");
    CHECK(events[4].event_type == "tracked");
    fs::remove(testDB);
}

TEST_CASE("Database - excluded paths are not marked deleted", "[Database][History]") {
    const std::string testDB = getTestDBPath();
    Database db(testDB);
    REQUIRE(db.init());
    const std::string root = fs::absolute("fmpp_excluded_root").lexically_normal().string();
    const std::string path = (fs::path(root) / "keep.log").string();

    const auto firstScan = db.beginScan(root);
    CHECK(db.observeFile(firstScan, root, path, "hash", "time") == "tracked");
    db.completeScan(firstScan, root, {path});

    const auto secondScan = db.beginScan(root);
    db.markPathSeen(secondScan, path);
    CHECK(db.completeScan(secondScan, root, {path}).empty());
    FileRecord record;
    REQUIRE(db.getFileRecord(path, record));
    CHECK(record.present);
    CHECK(db.getEvents(path).size() == 1);
    fs::remove(testDB);
}

TEST_CASE("Database - migrates the previous files schema", "[Database][Migration]") {
    const std::string testDB = getTestDBPath();
    sqlite3 *legacy = nullptr;
    REQUIRE(sqlite3_open(testDB.c_str(), &legacy) == SQLITE_OK);
    REQUIRE(sqlite3_exec(legacy,
                         "CREATE TABLE files (id INTEGER PRIMARY KEY AUTOINCREMENT, path TEXT UNIQUE, hash TEXT, last_modified TEXT);"
                         "INSERT INTO files(path, hash, last_modified) VALUES ('legacy_file.txt', 'old-hash', 'old-time');",
                         nullptr, nullptr, nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_close(legacy) == SQLITE_OK);

    Database db(testDB);
    REQUIRE(db.init());
    FileRecord record;
    const std::string normalizedPath = fs::absolute("legacy_file.txt").lexically_normal().string();
    REQUIRE(db.getFileRecord(normalizedPath, record));
    CHECK(record.hash == "old-hash");
    CHECK(record.observed_hash == "old-hash");
    CHECK(record.present);
    fs::remove(testDB);
}

#endif // TEST_DATABASE_HPP
