#ifndef TEST_FILE_SCANNER_HPP
#define TEST_FILE_SCANNER_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>

#include "../src/FileScanner.hpp"

namespace fs = std::filesystem;

// Test case for directory scanning with exclusions.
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

#endif // TEST_FILE_SCANNER_HPP