# License: GPL-3.0 license | GNU General Public License v3.0
# Purpose: This file configures the build process for the fmpp project.
# Key Components:
# - Sets the minimum CMake version and project details.
# - Configures C++ standard and required packages.
# - Defines source files and executable targets.
# - Configures testing and installs the executable and config files.

cmake_minimum_required(VERSION 3.30)
project(fmpp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

# Find required packages
find_package(OpenSSL REQUIRED)
find_package(SQLite3 REQUIRED)

# Define source files
set(SRC_FILES
    src/Database.cpp
    src/Hasher.cpp
    src/FileScanner.cpp
    src/Alert.cpp
    src/Main.cpp
)

# Add executable
add_executable(fmpp ${SRC_FILES})

# Define version for the program
add_definitions(-DFMPP_VERSION="${PROJECT_VERSION}")

# Link necessary libraries
target_link_libraries(fmpp PRIVATE SQLite::SQLite3 OpenSSL::Crypto stdc++fs)

# Add Catch2 from submodule
add_subdirectory(external/Catch2)

# Option to build tests (default: ON)
option(BUILD_TESTS "Build the test suite" ON)

# Optional test target
if(BUILD_TESTS)
    # ---- Testing Setup ----
    list(FILTER SRC_FILES EXCLUDE REGEX "src/Main.cpp")
    add_executable(tests tests/TestMain.cpp ${SRC_FILES})
    target_link_libraries(tests PRIVATE Catch2::Catch2WithMain SQLite::SQLite3 OpenSSL::Crypto)

    # Enable testing
    enable_testing()

    # Automatically discover and register test
    include(CTest)
    include(Catch)
    catch_discover_tests(tests)

    # Custom target to run tests after build
    add_custom_target(run_tests ALL
        COMMAND ${CMAKE_BINARY_DIR}/tests
        COMMENT "Running tests after build"
    )
endif()

# Set compiler flags
target_compile_options(fmpp PRIVATE -Wall -Wextra)

# Install executable
install(TARGETS fmpp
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