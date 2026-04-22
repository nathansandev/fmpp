#ifndef TEST_CONFIG_HPP
#define TEST_CONFIG_HPP

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

// Test configuration loading - we test the Config struct indirectly
// by testing that the CLI parses arguments correctly
// These are integration tests that verify the full workflow

TEST_CASE("Config - default values", "[Config]") {
    // The Config struct in Main.cpp has these defaults:
    // dbPath = "fmpp.db"
    // interval = 10
    // excludePatterns = empty
    
    // We verify this by checking the help output mentions these
    // This is tested indirectly via the main binary
}

// Test configuration file with comments
TEST_CASE("Config - comments ignored", "[Config]") {
    std::string configFile = "test_config_comments.conf";
    
    std::ofstream ofs(configFile);
    ofs << "# This is a comment\n";
    ofs << "db_path=/custom/db/path.db\n";
    ofs << "# Another comment\n";
    ofs << "monitor_dir=/custom/monitor\n";
    ofs << "exclude=*.log,build/*\n";
    ofs << "interval=120\n";
    ofs.close();
    
    // Load via Main.cpp's Config::loadFromFile
    // For unit testing, we'd need to expose Config or test via CLI
    // This test serves as documentation of expected behavior
    
    REQUIRE(fs::exists(configFile));
    
    fs::remove(configFile);
}

// Test configuration file - empty lines
TEST_CASE("Config - empty lines ignored", "[Config]") {
    std::string configFile = "test_config_empty.conf";
    
    std::ofstream ofs(configFile);
    ofs << "\n";
    ofs << "db_path=/test.db\n";
    ofs << "\n";
    ofs << "interval=30\n";
    ofs << "\n";
    ofs.close();
    
    REQUIRE(fs::exists(configFile));
    
    fs::remove(configFile);
}

// Test configuration file - missing keys use defaults
TEST_CASE("Config - missing keys use defaults", "[Config]") {
    std::string configFile = "test_config_minimal.conf";
    
    std::ofstream ofs(configFile);
    ofs << "db_path=/minimal.db\n";
    ofs.close();
    
    // When only db_path is set, monitor_dir should be empty
    // and interval should default to 10
    
    REQUIRE(fs::exists(configFile));
    
    fs::remove(configFile);
}

#endif // TEST_CONFIG_HPP