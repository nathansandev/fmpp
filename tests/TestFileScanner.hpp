#ifndef TEST_FILE_SCANNER_HPP
#define TEST_FILE_SCANNER_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>

#include "../src/FileScanner.hpp"

namespace fs = std::filesystem;

// Helper to create test directory structure
void createTestDir(const std::string& base) {
    fs::remove_all(base);
    fs::create_directory(base);
    fs::create_directory(base + "/src");
    fs::create_directory(base + "/build");
    fs::create_directory(base + "/include");
    fs::create_directory(base + "/node_modules");
    fs::create_directory(base + "/node_modules/pkg");
    fs::create_directory(base + "/src/lib");
    
    // Create test files
    std::ofstream(base + "/main.cpp", std::ios::binary) << "int main() {}";
    std::ofstream(base + "/src/lib/helper.cpp", std::ios::binary) << "void help() {}";
    std::ofstream(base + "/build/output.o", std::ios::binary) << "object";
    std::ofstream(base + "/include/header.hpp", std::ios::binary) << "class Foo {};";
    std::ofstream(base + "/node_modules/pkg/index.js", std::ios::binary) << "module.exports = {};";
    std::ofstream(base + "/app.log", std::ios::binary) << "log data";
    std::ofstream(base + "/debug.log", std::ios::binary) << "debug info";
    std::ofstream(base + "/config.json", std::ios::binary) << "{}";
}

// Helper to cleanup test directory
void cleanupTestDir(const std::string& base) {
    fs::remove(base + "/main.cpp");
    fs::remove(base + "/src/lib/helper.cpp");
    fs::remove(base + "/build/output.o");
    fs::remove(base + "/include/header.hpp");
    fs::remove(base + "/node_modules/pkg/index.js");
    fs::remove(base + "/app.log");
    fs::remove(base + "/debug.log");
    fs::remove(base + "/config.json");
    fs::remove(base + "/src/lib");
    fs::remove(base + "/src");
    fs::remove(base + "/build");
    fs::remove(base + "/include");
    fs::remove(base + "/node_modules/pkg");
    fs::remove(base + "/node_modules");
    fs::remove(base);
}

// Test basic directory scanning
TEST_CASE("FileScanner - basic scan", "[FileScanner]") {
    std::string testDir = "test_scan_dir";
    createTestDir(testDir);
    
    auto files = FileScanner::scanDirectory(testDir);
    REQUIRE(files.size() == 8);
    
    cleanupTestDir(testDir);
}

// Test exclude pattern - build directory
TEST_CASE("FileScanner - exclude build/*", "[FileScanner]") {
    std::string testDir = "test_exclude_build";
    createTestDir(testDir);
    
    auto files = FileScanner::scanDirectory(testDir, {"build/*"});
    REQUIRE(files.size() == 7);
    for (const auto& f : files) {
        const auto relativePath = fs::relative(f, testDir).generic_string();
        REQUIRE(relativePath.rfind("build/", 0) != 0);
    }
    
    cleanupTestDir(testDir);
}

// Test exclude pattern - node_modules
TEST_CASE("FileScanner - exclude node_modules/*", "[FileScanner]") {
    std::string testDir = "test_exclude_node";
    createTestDir(testDir);
    
    auto files = FileScanner::scanDirectory(testDir, {"node_modules/*"});
    REQUIRE(files.size() == 7);
    for (const auto& f : files) {
        REQUIRE(f.find("/node_modules/") == std::string::npos);
    }
    
    cleanupTestDir(testDir);
}

// Test exclude pattern - multiple patterns
TEST_CASE("FileScanner - exclude multiple patterns", "[FileScanner]") {
    std::string testDir = "test_exclude_multi";
    createTestDir(testDir);
    
    auto files = FileScanner::scanDirectory(testDir, {"build/*", "node_modules/*"});
    REQUIRE(files.size() == 6);
    
    cleanupTestDir(testDir);
}

// Test exclude pattern - glob *.log
TEST_CASE("FileScanner - exclude *.log", "[FileScanner]") {
    std::string testDir = "test_exclude_log";
    createTestDir(testDir);
    
    auto files = FileScanner::scanDirectory(testDir, {"*.log"});
    REQUIRE(files.size() == 6);
    for (const auto& f : files) {
        REQUIRE(f.find(".log") == std::string::npos);
    }
    
    cleanupTestDir(testDir);
}

// Test exclude pattern - combined patterns
TEST_CASE("FileScanner - complex exclude patterns", "[FileScanner]") {
    std::string testDir = "test_exclude_complex";
    createTestDir(testDir);
    
    auto files = FileScanner::scanDirectory(testDir, {"build/*", "node_modules/*", "*.log"});
    REQUIRE(files.size() == 4); // source files, header, and config remain
    
    cleanupTestDir(testDir);
}

// Test exclude pattern - single file extension
TEST_CASE("FileScanner - exclude .cpp files", "[FileScanner]") {
    std::string testDir = "test_exclude_cpp";
    createTestDir(testDir);
    
    auto files = FileScanner::scanDirectory(testDir, {"*.cpp"});
    REQUIRE(files.size() == 6); // All except main.cpp and helper.cpp
    
    cleanupTestDir(testDir);
}

// Test empty directory
TEST_CASE("FileScanner - empty directory", "[FileScanner]") {
    std::string testDir = "test_empty_dir";
    fs::create_directory(testDir);
    
    auto files = FileScanner::scanDirectory(testDir);
    REQUIRE(files.empty());
    
    fs::remove(testDir);
}

// Test non-existent directory (should throw)
TEST_CASE("FileScanner - non-existent directory", "[FileScanner]") {
    REQUIRE_THROWS(FileScanner::scanDirectory("/nonexistent/directory/xyz"));
}

// Test file exclusion edge case - hidden files
TEST_CASE("FileScanner - hidden files", "[FileScanner]") {
    std::string testDir = "test_hidden";
    fs::create_directory(testDir);
    std::ofstream(testDir + "/visible.txt", std::ios::binary) << "visible";
    std::ofstream(testDir + "/.hidden", std::ios::binary) << "hidden";
    
    auto files = FileScanner::scanDirectory(testDir);
    REQUIRE(files.size() == 2);
    
    fs::remove(testDir + "/visible.txt");
    fs::remove(testDir + "/.hidden");
    fs::remove(testDir);
}

// Test with exclude patterns but no matching files
TEST_CASE("FileScanner - exclude pattern no match", "[FileScanner]") {
    std::string testDir = "test_no_match";
    fs::create_directory(testDir);
    std::ofstream(testDir + "/file.txt", std::ios::binary) << "content";
    
    auto files = FileScanner::scanDirectory(testDir, {"*.xyz"});
    REQUIRE(files.size() == 1);
    
    fs::remove(testDir + "/file.txt");
    fs::remove(testDir);
}

TEST_CASE("FileScanner - glob metacharacters are treated literally", "[FileScanner]") {
    const std::string testDir = "test_literal_glob";
    fs::create_directory(testDir);
    std::ofstream(testDir + "/file[1].txt", std::ios::binary) << "literal";
    std::ofstream(testDir + "/file1.txt", std::ios::binary) << "different";

    const auto files = FileScanner::scanDirectory(testDir, {"file[1].txt"});
    REQUIRE(files.size() == 1);
    CHECK(files.front().find("file1.txt") != std::string::npos);

    fs::remove(testDir + "/file[1].txt");
    fs::remove(testDir + "/file1.txt");
    fs::remove(testDir);
}

// Test recursive exclusion - exclude all .o files anywhere
TEST_CASE("FileScanner - recursive exclusion", "[FileScanner]") {
    std::string testDir = "test_recursive";
    createTestDir(testDir);
    
    // .o files should be excluded
    auto files = FileScanner::scanDirectory(testDir, {"*.o"});
    for (const auto& f : files) {
        REQUIRE(f.find(".o") == std::string::npos);
    }
    
    cleanupTestDir(testDir);
}

#endif // TEST_FILE_SCANNER_HPP
