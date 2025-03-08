CMAKE_MINIMUM_REQUIRED(VERSION 3.30)
project(fmpp VERSION 0.1 LANGUAGES CXX)

SET(CMAKE_CXX_STANDARD 23)

# Find required packages
FIND_PACKAGE(OpenSSL REQUIRED)
FIND_PACKAGE(SQLite3 REQUIRED)

FILE(GLOB SRC_FILES "src/*.cpp" "src/*/*.cpp")

ADD_EXECUTABLE(fmpp ${SRC_FILES})

# Define version for the program
add_definitions(-DFMPP_VERSION="${PROJECT_VERSION}")

# Link necessary libraries
TARGET_LINK_LIBRARIES(fmpp PRIVATE SQLite::SQLite3 PRIVATE OpenSSL::Crypto stdc++fs)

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

# Option to build tests (default: OFF)
option(BUILD_TESTS "Build the test suite" ON)

# Optional test target
if(BUILD_TESTS)
    # ---- Testing Setup ----
    ADD_EXECUTABLE(tests tests/test_main.cpp ${SOURCES})
    TARGET_LINK_LIBRARIES(tests PRIVATE Catch2::Catch2WithMain SQLite::SQLite3 OpenSSL::Crypto)

    # Register tests with CTest
    INCLUDE(CTest)
    INCLUDE(Catch)
    CATCH_DISCOVER_TESTS(tests)
endif()

# Set compiler flags
TARGET_COMPILE_OPTIONS(fmpp PRIVATE -Wall -Wextra)

# Install executable
INSTALL(TARGETS fmpp
    RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}/bin
)

# Install config file
install(FILES fmpp.conf
    DESTINATION /etc/fmpp
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)

# Create and install data directory
install(DIRECTORY
    DESTINATION /var/lib/fmpp
    DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)
