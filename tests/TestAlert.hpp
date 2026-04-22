#ifndef TEST_ALERT_HPP
#define TEST_ALERT_HPP

#include <catch2/catch_test_macros.hpp>
#include <sstream>
#include <iostream>

#include "../src/Alert.hpp"

// Test Alert functionality - just verify it doesn't crash and produces output
TEST_CASE("Alert - notifyChange produces output", "[Alert]") {
    // Capture stdout
    std::streambuf* oldBuf = std::cout.rdbuf();
    std::ostringstream capture;
    std::cout.rdbuf(capture.rdbuf());
    
    // Call notifyChange - should print to stdout
    Alert::notifyChange("/test/path/file.txt");
    
    // Restore stdout
    std::cout.rdbuf(oldBuf);
    
    // Check the output contains the expected text
    std::string output = capture.str();
    REQUIRE(output.find("ALERT") != std::string::npos);
    REQUIRE(output.find("file.txt") != std::string::npos);
    REQUIRE(output.find("changed") != std::string::npos);
}

// Test Alert with different paths
TEST_CASE("Alert - different file paths", "[Alert]") {
    std::streambuf* oldBuf = std::cout.rdbuf();
    std::ostringstream capture;
    std::cout.rdbuf(capture.rdbuf());
    
    Alert::notifyChange("/var/www/index.html");
    std::string output1 = capture.str();
    capture.str("");
    capture.clear();
    
    Alert::notifyChange("/etc/passwd");
    std::string output2 = capture.str();
    
    std::cout.rdbuf(oldBuf);
    
    REQUIRE(output1.find("index.html") != std::string::npos);
    REQUIRE(output2.find("passwd") != std::string::npos);
}

// Test Alert with empty path
TEST_CASE("Alert - empty path", "[Alert]") {
    std::streambuf* oldBuf = std::cout.rdbuf();
    std::ostringstream capture;
    std::cout.rdbuf(capture.rdbuf());
    
    Alert::notifyChange("");
    
    std::cout.rdbuf(oldBuf);
    
    std::string output = capture.str();
    REQUIRE(output.find("ALERT") != std::string::npos);
}

#endif // TEST_ALERT_HPP