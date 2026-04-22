# License: GPL-3.0 license | GNU General Public License v3.0
# Purpose: Enhanced CMake configuration with git-based versioning and all Makefile targets
# This replaces the Makefile with pure CMake functionality

cmake_minimum_required(VERSION 3.30)
project(fmpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

# =============================================================================
# Git-based version management
# =============================================================================

# Function to extract version from git tags
function(extract_git_version VERSION_VAR)
    # Try to get exact tag first
    execute_process(
        COMMAND git describe --tags --exact-match --match "v[0-9]*.[0-9]*.[0-9]*"
        OUTPUT_VARIABLE EXACT_TAG
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )

    if(EXACT_TAG)
        set(GIT_VERSION ${EXACT_TAG})
    else()
        # Try to get base tag
        execute_process(
            COMMAND git describe --tags --abbrev=0 --match "v[0-9]*.[0-9]*.[0-9]*"
            OUTPUT_VARIABLE BASE_TAG
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )

        if(BASE_TAG)
            # Get commit count since base tag
            execute_process(
                COMMAND git rev-list --count ${BASE_TAG}..HEAD
                OUTPUT_VARIABLE COMMIT_COUNT
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
            # Get short SHA
            execute_process(
                COMMAND git rev-parse --short HEAD
                OUTPUT_VARIABLE SHORT_SHA
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
            set(GIT_VERSION "${BASE_TAG}-dev+${COMMIT_COUNT}.${SHORT_SHA}")
        else()
            # No tags found, use default
            execute_process(
                COMMAND git rev-list --count HEAD
                OUTPUT_VARIABLE COMMIT_COUNT
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
            execute_process(
                COMMAND git rev-parse --short HEAD
                OUTPUT_VARIABLE SHORT_SHA
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
            if(COMMIT_COUNT AND SHORT_SHA)
                set(GIT_VERSION "v0.0.0-dev+${COMMIT_COUNT}.${SHORT_SHA}")
            else()
                set(GIT_VERSION "v0.0.0")
            endif()
        endif()
    endif()

    set(${VERSION_VAR} ${GIT_VERSION} PARENT_SCOPE)
endfunction()

# Function to extract commit SHA
function(extract_git_commit COMMIT_VAR)
    execute_process(
        COMMAND git rev-parse --short HEAD
        OUTPUT_VARIABLE GIT_COMMIT
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )

    if(GIT_COMMIT STREQUAL "")
        set(GIT_COMMIT "unknown")
    endif()

    set(${COMMIT_VAR} ${GIT_COMMIT} PARENT_SCOPE)
endfunction()

# Function to extract build date
function(extract_build_date DATE_VAR)
    execute_process(
        COMMAND date -u +%Y-%m-%dT%H:%M:%SZ
        OUTPUT_VARIABLE BUILD_DATE
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    set(${DATE_VAR} ${BUILD_DATE} PARENT_SCOPE)
endfunction()

# Extract version information
extract_git_version(FMPP_VERSION_STRING)
extract_git_commit(FMPP_COMMIT)
extract_build_date(FMPP_BUILD_DATE)

# Parse version components
string(REGEX REPLACE "^v" "" FMPP_VERSION_SHORT "${FMPP_VERSION_STRING}")
string(REGEX MATCH "^[0-9]+" FMPP_VERSION_MAJOR "${FMPP_VERSION_SHORT}")
string(REGEX REPLACE "^[0-9]+\\.([0-9]+).*" "\\1" FMPP_VERSION_MINOR "${FMPP_VERSION_SHORT}")
string(REGEX REPLACE "^[0-9]+\\.[0-9]+\\.([0-9]+).*" "\\1" FMPP_VERSION_PATCH "${FMPP_VERSION_SHORT}")

# Extract build metadata for dev versions
if(FMPP_VERSION_STRING MATCHES "-dev\\+")
    string(REGEX REPLACE ".*-dev\\+(.+)" "\\1" FMPP_VERSION_BUILD_METADATA "${FMPP_VERSION_STRING}")
    set(FMPP_VERSION_IS_PRERELEASE TRUE)
else()
    set(FMPP_VERSION_BUILD_METADATA "")
    set(FMPP_VERSION_IS_PRERELEASE FALSE)
endif()

# =============================================================================
# Display version information
# =============================================================================
message(STATUS "============================================")
message(STATUS "FMPP Version Information")
message(STATUS "============================================")
message(STATUS "Version:    ${FMPP_VERSION_STRING}")
message(STATUS "Commit:     ${FMPP_COMMIT}")
message(STATUS "Build Date: ${FMPP_BUILD_DATE}")
message(STATUS "============================================")

# =============================================================================
# Find required packages
# =============================================================================
find_package(OpenSSL REQUIRED)
find_package(SQLite3 REQUIRED)

# Create SQLite3::SQLite3 imported target if find_package didn't provide it
if(NOT TARGET SQLite3::SQLite3)
    add_library(SQLite3::SQLite3 UNKNOWN IMPORTED)
    set_target_properties(SQLite3::SQLite3 PROPERTIES
        IMPORTED_LOCATION "${SQLITE3_LIBRARIES}"
        INTERFACE_INCLUDE_DIRECTORIES "${SQLITE3_INCLUDE_DIRS}"
    )
endif()

# =============================================================================
# Define source files
# =============================================================================
set(SRC_FILES
    src/Database.cpp
    src/Hasher.cpp
    src/FileScanner.cpp
    src/Alert.cpp
    src/Main.cpp
)

# =============================================================================
# Add executable
# =============================================================================
add_executable(fmpp ${SRC_FILES})

# Add version information as compile definitions
target_compile_definitions(fmpp PRIVATE
    FMPP_VERSION_STRING="${FMPP_VERSION_STRING}"
    FMPP_VERSION_COMMIT="${FMPP_COMMIT}"
    FMPP_VERSION_BUILD_DATE="${FMPP_BUILD_DATE}"
)

# Link necessary libraries
target_link_libraries(fmpp PRIVATE SQLite3::SQLite3 OpenSSL::Crypto stdc++fs)

# =============================================================================
# Compiler flags
# =============================================================================
target_compile_options(fmpp PRIVATE -Wall -Wextra)

# =============================================================================
# Add Catch2 from submodule (only if building tests and submodule exists)
# =============================================================================
option(BUILD_TESTS "Build the test suite" ON)

if(BUILD_TESTS AND EXISTS "${CMAKE_SOURCE_DIR}/external/Catch2/CMakeLists.txt")
    add_subdirectory(external/Catch2)

    # Optional test target
    list(FILTER SRC_FILES EXCLUDE REGEX "src/Main.cpp")
    add_executable(tests tests/TestMain.cpp ${SRC_FILES})
    target_link_libraries(tests PRIVATE Catch2::Catch2WithMain SQLite3::SQLite3 OpenSSL::Crypto)

    # Enable testing
    enable_testing()
    include(CTest)
    include(Catch)
    catch_discover_tests(tests)

    # Custom target to run tests after build
    add_custom_target(run_tests ALL
        COMMAND ${CMAKE_BINARY_DIR}/tests
        COMMENT "Running tests after build"
    )
elseif(BUILD_TESTS)
    message(WARNING "BUILD_TESTS is ON but Catch2 submodule not found. Skipping test build.")
    message(STATUS "To build tests, run: git submodule update --init --recursive")
endif()

# =============================================================================
# Installation
# =============================================================================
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

# =============================================================================
# Custom targets (replacing Makefile targets)
# =============================================================================

# Clean target (more thorough than standard clean)
add_custom_target(distclean
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}
    COMMENT "Removing entire build directory"
)

# Debug build target
add_custom_target(debug
    COMMAND ${CMAKE_COMMAND} -DCMAKE_BUILD_TYPE=Debug ${CMAKE_SOURCE_DIR}
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target fmpp
    COMMENT "Building fmpp in debug mode"
)

# Release build target
add_custom_target(release_build
    COMMAND ${CMAKE_COMMAND} -DCMAKE_BUILD_TYPE=Release ${CMAKE_SOURCE_DIR}
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target fmpp
    COMMENT "Building fmpp in release mode"
)

# Run target
add_custom_target(run
    COMMAND ${CMAKE_BINARY_DIR}/fmpp --version
    DEPENDS fmpp
    COMMENT "Running fmpp --version"
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

# Version target
add_custom_target(version
    COMMAND ${CMAKE_COMMAND} -E echo "Version:    ${FMPP_VERSION_STRING}"
    COMMAND ${CMAKE_COMMAND} -E echo "Commit:     ${FMPP_COMMIT}"
    COMMAND ${CMAKE_COMMAND} -E echo "Build Date: ${FMPP_BUILD_DATE}"
    COMMENT "Displaying version information"
)

# =============================================================================
# Release target (create versioned release artifacts)
# =============================================================================

# Detect platform for release naming
if(UNIX)
    if(APPLE)
        set(RELEASE_PLATFORM "darwin")
    else()
        set(RELEASE_PLATFORM "linux")
    endif()
else()
    set(RELEASE_PLATFORM "windows")
endif()

# Detect architecture
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|ARM64")
        set(RELEASE_ARCH "arm64")
    else()
        set(RELEASE_ARCH "amd64")
    endif()
else()
    set(RELEASE_ARCH "386")
endif()

# Create release directory
set(RELEASE_DIR ${CMAKE_BINARY_DIR}/release)
file(MAKE_DIRECTORY ${RELEASE_DIR})

# Parse version for filename (remove special characters)
string(REPLACE "-dev+${FMPP_VERSION_BUILD_METADATA}" "" RELEASE_VERSION_BASE "${FMPP_VERSION_SHORT}")
set(RELEASE_BINARY_NAME "fmpp-${RELEASE_VERSION_BASE}-${RELEASE_PLATFORM}-${RELEASE_ARCH}")
set(RELEASE_INSTALLER_NAME "fmpp-${RELEASE_VERSION_BASE}-install.sh")
set(RELEASE_CHECKSUMS_NAME "fmpp-${RELEASE_VERSION_BASE}-SHA256SUMS")

# Release target
add_custom_target(release
    COMMAND ${CMAKE_COMMAND} -E env MESSAGE="Preparing release ${FMPP_VERSION_STRING}" bash -c "echo \"$$MESSAGE\""
    COMMAND ${CMAKE_COMMAND} -E make_directory ${RELEASE_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_BINARY_DIR}/fmpp ${RELEASE_DIR}/${RELEASE_BINARY_NAME}
    COMMAND bash -c "chmod +x ${RELEASE_DIR}/${RELEASE_BINARY_NAME}"
    COMMAND bash -c "echo \"Release binary: ${RELEASE_DIR}/${RELEASE_BINARY_NAME}\""
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/install.sh ${RELEASE_DIR}/${RELEASE_INSTALLER_NAME}
    COMMAND bash -c "chmod +x ${RELEASE_DIR}/${RELEASE_INSTALLER_NAME}"
    COMMAND bash -c "echo \"Release installer: ${RELEASE_DIR}/${RELEASE_INSTALLER_NAME}\""
    COMMAND bash -c "cd ${RELEASE_DIR} && sha256sum ${RELEASE_BINARY_NAME} ${RELEASE_INSTALLER_NAME} > ${RELEASE_CHECKSUMS_NAME}"
    COMMAND bash -c "echo \"Checksums: ${RELEASE_DIR}/${RELEASE_CHECKSUMS_NAME}\""
    COMMAND bash -c "echo \"\""
    COMMAND bash -c "echo \"Release complete: ${RELEASE_DIR}/\""
    COMMAND bash -c "echo \"Files created:\""
    COMMAND bash -c "ls -lh ${RELEASE_DIR}/"
    DEPENDS fmpp
    COMMENT "Creating release artifacts"
)

# =============================================================================
# Configuration summary
# =============================================================================
message(STATUS "")
message(STATUS "============================================")
message(STATUS "Configuration Summary")
message(STATUS "============================================")
message(STATUS "Build type:     ${CMAKE_BUILD_TYPE}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "Build tests:    ${BUILD_TESTS}")
message(STATUS "Platform:       ${RELEASE_PLATFORM}-${RELEASE_ARCH}")
message(STATUS "============================================")
message(STATUS "")
message(STATUS "Common commands:")
message(STATUS "  cmake --build .                    # Build")
message(STATUS "  cmake --build . --target show_help # Show all targets")
message(STATUS "  cmake --build . --target release   # Create release")
message(STATUS "  ctest                               # Run tests")
message(STATUS "============================================")
