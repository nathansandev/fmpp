#ifndef TEST_DATABASE_HPP
#define TEST_DATABASE_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>

#include "../src/Database.hpp"

namespace fs = std::filesystem;

// Test case for database operations.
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

#endif // TEST_DATABASE_HPP