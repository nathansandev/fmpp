#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "../src/Hasher.hpp"
#include "../src/FileScanner.hpp"
#include "../src/Database.hpp"
#include <fstream>
#include <filesystem>

// Test SHA256 hashing with a known file
TEST_CASE("SHA256 hashing", "[Hasher]") {
    std::string testFile = "test_file.txt";
    // Create a temporary file with known content (binary mode, no newline)
    std::ofstream ofs(testFile, std::ios::binary);
    ofs << "Hello, World!";
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    // Precomputed SHA256 hash for "Hello, World!" (no newline)
    std::string expectedHash = "dffd6021bb2bd5b0af676290809ec3a53191dd81c7f70a4b28688a362182986f";
    REQUIRE(hash == expectedHash);

    // Cleanup
    std::filesystem::remove(testFile);
}

// Test directory scanning functionality
TEST_CASE("Directory scanning", "[FileScanner]") {
    std::string testDir = "test_dir";
    std::filesystem::create_directory(testDir);
    std::string testFile = testDir + "/test.txt";
    std::ofstream ofs(testFile, std::ios::binary);
    ofs << "Test";
    ofs.close();

    auto files = FileScanner::scanDirectory(testDir);
    REQUIRE(files.size() == 1);
    REQUIRE(files[0].find("test.txt") != std::string::npos);

    // Cleanup
    std::filesystem::remove(testFile);
    std::filesystem::remove(testDir);
}

// Test basic database operations and new features
TEST_CASE("Database operations and new features", "[Database]") {
    std::string testDB = "test_fmpp.db";
    Database db(testDB);
    REQUIRE(db.init() == true);

    std::string filePath = "/tmp/test.txt";
    std::string hash = "dummyhash";
    std::string lastModified = "dummytime";
    REQUIRE(db.insertOrUpdateFile(filePath, hash, lastModified) == true);

    std::string storedHash;
    REQUIRE(db.fileExists(filePath, storedHash) == true);
    REQUIRE(storedHash == hash);

    // Test getAllRecords
    auto records = db.getAllRecords();
    bool found = false;
    for (const auto &record : records) {
        if(record.path == filePath && record.hash == hash && record.last_modified == lastModified) {
            found = true;
            break;
        }
    }
    REQUIRE(found == true);

    // Test reset functionality: reset database and ensure no records exist
    REQUIRE(db.reset() == true);
    records = db.getAllRecords();
    REQUIRE(records.empty());

    // Cleanup test database file
    std::filesystem::remove(testDB);
}
