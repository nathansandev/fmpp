CMAKE_MINIMUM_REQUIRED(VERSION 3.30)
PROJECT(fmpp)

SET(CMAKE_CXX_STANDARD 23)

# Find required packages
FIND_PACKAGE(OpenSSL REQUIRED)
FIND_PACKAGE(SQLite3 REQUIRED)

FILE(GLOB SRC_FILES "src/*.cpp" "src/*/*.cpp")

ADD_EXECUTABLE(fmpp ${SRC_FILES})

# Link necessary libraries
TARGET_LINK_LIBRARIES(fmpp PRIVATE SQLite::SQLite3 PRIVATE OpenSSL::Crypto)

# Enable testing
ENABLE_TESTING()

# Add Catch2 from submodule
ADD_SUBDIRECTORY(external/Catch2)

# Source files
SET(SOURCES
    src/Database.cpp
    src/Hasher.cpp
    src/FileScanner.cpp
    src/Alert.cpp
)

# ---- Testing Setup ----
ADD_EXECUTABLE(tests tests/test_main.cpp ${SOURCES})
TARGET_LINK_LIBRARIES(tests PRIVATE Catch2::Catch2WithMain SQLite::SQLite3 OpenSSL::Crypto)

INCLUDE(Catch)
CATCH_DISCOVER_TESTS(tests)

# Register tests with CTest
INCLUDE(CTest)
INCLUDE(Catch)
CATCH_DISCOVER_TESTS(tests)