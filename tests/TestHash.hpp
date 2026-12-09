#ifndef TEST_HASH_HPP
#define TEST_HASH_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>
#include <vector>
#include <random>

#include "../src/Hasher.hpp"

namespace fs = std::filesystem;

// Test SHA-256 hashing with known string
TEST_CASE("SHA256 hashing - known string", "[Hasher]") {
    std::string testFile = "test_file.txt";
    std::ofstream ofs(testFile, std::ios::binary);
    ofs << "Hello, World!";
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    std::string expectedHash = "dffd6021bb2bd5b0af676290809ec3a53191dd81c7f70a4b28688a362182986f";
    REQUIRE(hash == expectedHash);

    fs::remove(testFile);
}

// Test SHA-256 with empty file
TEST_CASE("SHA256 hashing - empty file", "[Hasher]") {
    std::string testFile = "test_empty.txt";
    std::ofstream ofs(testFile, std::ios::binary);
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    std::string expectedHash = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    REQUIRE(hash == expectedHash);

    fs::remove(testFile);
}

// Test SHA-256 with binary data
TEST_CASE("SHA256 hashing - binary data", "[Hasher]") {
    std::string testFile = "test_binary.bin";
    std::ofstream ofs(testFile, std::ios::binary);
    // Write some binary data including null bytes
    const char binaryData[] = {'\x00', '\x01', '\x02', '\xFF', '\xFE', '\x00', '\x7F'};
    ofs.write(binaryData, sizeof(binaryData));
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    std::string expectedHash = "ffe27f491d30e91a43cb85a61ec901955f6b9afbd101bb15b00c43e2982097d1";
    REQUIRE(hash == expectedHash);

    fs::remove(testFile);
}

// Test SHA-256 with large file (1MB)
TEST_CASE("SHA256 hashing - large file", "[Hasher]") {
    std::string testFile = "test_large.bin";
    std::ofstream ofs(testFile, std::ios::binary);
    
    // Generate 1MB of random-ish data
    std::vector<char> buffer(1024 * 1024);
    for (size_t i = 0; i < buffer.size(); i++) {
        buffer[i] = static_cast<char>(i % 256);
    }
    ofs.write(buffer.data(), buffer.size());
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    REQUIRE(hash.length() == 64);
    // Don't check exact hash for large files, just ensure it produces valid SHA256
    REQUIRE(hash.find_first_not_of("0123456789abcdef") == std::string::npos);

    fs::remove(testFile);
}

// Test SHA-256 with repeated pattern
TEST_CASE("SHA256 hashing - repeated pattern", "[Hasher]") {
    std::string testFile = "test_pattern.txt";
    std::ofstream ofs(testFile, std::ios::binary);
    // Write "TEST" repeated 1000 times
    for (int i = 0; i < 1000; i++) {
        ofs << "TEST";
    }
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    REQUIRE(hash.length() == 64);

    fs::remove(testFile);
}

// Test SHA-256 with special characters
TEST_CASE("SHA256 hashing - special characters", "[Hasher]") {
    std::string testFile = "test_special.txt";
    std::ofstream ofs(testFile, std::ios::binary);
    ofs << "Line1\nLine2\tTabbed\r\nWindows\rUnix\n";
    ofs.close();

    std::string hash = Hasher::computeSHA256(testFile);
    REQUIRE(hash.length() == 64);

    fs::remove(testFile);
}

// Test file not found exception
TEST_CASE("SHA256 hashing - file not found", "[Hasher]") {
    REQUIRE_THROWS(Hasher::computeSHA256("/nonexistent/path/to/file.xyz"));
}

#endif // TEST_HASH_HPP
