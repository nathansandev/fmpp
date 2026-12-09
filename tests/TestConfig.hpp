#ifndef TEST_CONFIG_HPP
#define TEST_CONFIG_HPP

#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <string>
#include <cstdlib>
#include "../src/Config.hpp"

TEST_CASE("Config parses values, comments, whitespace, and exclusions", "[Config]") {
    const std::string path = "test_config.conf";
    {
        std::ofstream file(path);
        file << "# comment\n"
             << " db_path = /tmp/fmpp.db \n"
             << "monitor_dir=/srv/www\n"
             << "exclude=*.log, build/*, , .git/*\n"
             << "interval=30\n";
    }

    Config config;
    REQUIRE(config.loadFromFile(path));
    CHECK(config.dbPath == "/tmp/fmpp.db");
    CHECK(config.monitorDir == "/srv/www");
    const std::vector<std::string> expectedPatterns{"*.log", "build/*", ".git/*"};
    CHECK(config.excludePatterns == expectedPatterns);
    CHECK(config.interval == 30);
    std::filesystem::remove(path);
}

TEST_CASE("Config keeps documented built-in defaults", "[Config]") {
    const Config config;
    CHECK(config.dbPath == "fmpp.db");
    CHECK(config.monitorDir.empty());
    CHECK(config.excludePatterns.empty());
    CHECK(config.interval == 60);
}

TEST_CASE("Config rejects invalid monitoring intervals", "[Config]") {
    const std::string path = "test_config_invalid_interval.conf";
    {
        std::ofstream file(path);
        file << "interval=0\n";
    }
    Config config;
    REQUIRE_THROWS(config.loadFromFile(path));
    std::filesystem::remove(path);
}

TEST_CASE("Config discovery prefers the user XDG config", "[Config]") {
    const auto root = std::filesystem::temp_directory_path() / "fmpp-test-xdg-config";
    const auto configDir = root / "fmpp";
    std::filesystem::create_directories(configDir);
    std::ofstream(configDir / "fmpp.conf") << "interval=30\n";

    const char *previous = std::getenv("XDG_CONFIG_HOME");
    const std::string previousValue = previous ? previous : "";
    const bool hadPrevious = previous != nullptr;
    REQUIRE(setenv("XDG_CONFIG_HOME", root.c_str(), 1) == 0);
    CHECK(defaultConfigPath() == (configDir / "fmpp.conf").string());
    if (hadPrevious) setenv("XDG_CONFIG_HOME", previousValue.c_str(), 1);
    else unsetenv("XDG_CONFIG_HOME");

    std::filesystem::remove_all(root);
}

#endif // TEST_CONFIG_HPP
