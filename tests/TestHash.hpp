#ifndef TEST_HASH_HPP
#define TEST_HASH_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>

#include "../src/Hasher.hpp"

namespace fs = std::filesystem;

// Test case for SHA-256 hashing.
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

#endif // TEST_HASH_HPP