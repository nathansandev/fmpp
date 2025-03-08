#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "../src/Hasher.hpp"
#include "../src/FileScanner.hpp"
#include "../src/Database.hpp"
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

TEST_CASE("SHA256 hashing", "[Hasher]") {
    std::string testFile = "test_file.txt";
    std::ofstream ofs(testFile, std::ios::binary);
    ofs << "Hello, World!";
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    std::string expectedHash = "dffd6021bb2bd5b0af676290809ec3a53191dd81c7f70a4b28688a362182986f";
    REQUIRE(hash == expectedHash);

    fs::remove(testFile);
}

TEST_CASE("Directory scanning with exclusions", "[FileScanner]") {
    std::string testDir = "test_dir";
    fs::create_directory(testDir);
    std::string subDir = testDir + "/build";
    fs::create_directory(subDir);
    std::string testFile1 = testDir + "/test.txt";
    std::ofstream ofs1(testFile1, std::ios::binary);
    ofs1 << "Test1";
    ofs1.close();
    std::string testFile2 = subDir + "/build.log";
    std::ofstream ofs2(testFile2, std::ios::binary);
    ofs2 << "Test2";
    ofs2.close();
    std::string testFile3 = testDir + "/main.log";
    std::ofstream ofs3(testFile3, std::ios::binary);
    ofs3 << "Test3";
    ofs3.close();

    auto files = FileScanner::scanDirectory(testDir);
    REQUIRE(files.size() == 3);

    auto files2 = FileScanner::scanDirectory(testDir, {"build/*"});
    REQUIRE(files2.size() == 2);
    for (const auto &file : files2) {
        REQUIRE(file.find("build.log") == std::string::npos);
    }

    auto files3 = FileScanner::scanDirectory(testDir, {"*.log"});
    REQUIRE(files3.size() == 1);
    REQUIRE(files3[0].find("test.txt") != std::string::npos);

    fs::remove(testFile1);
    fs::remove(testFile2);
    fs::remove(testFile3);
    fs::remove(subDir);
    fs::remove(testDir);
}

TEST_CASE("Database operations", "[Database]") {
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

    auto records = db.getAllRecords();
    bool found = false;
    for (const auto &record : records) {
        if (record.path == filePath && record.hash == hash && record.last_modified == lastModified) {
            found = true;
            break;
        }
    }
    REQUIRE(found == true);

    REQUIRE(db.reset() == true);
    records = db.getAllRecords();
    REQUIRE(records.empty());

    fs::remove(testDB);
}