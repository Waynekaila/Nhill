cmake_minimum_required(VERSION 3.21)
project(nhill VERSION 3.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# The server only targets Linux hosts; the client targets Windows, Linux, Android.
option(NHILL_BUILD_SERVER "Build the backend (Linux)" ${UNIX})
option(NHILL_BUILD_CLIENT "Build the Qt client and admin console" ON)
option(NHILL_BUILD_TESTS  "Build tests" ON)
option(NHILL_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
# Only the "remember me" test against the platform credential store (Windows / Android CI).
option(NHILL_BUILD_KEYCHAIN_TEST "Build the OS credential store test (tests/keychain)" OFF)

if(ANDROID)
    set(NHILL_BUILD_SERVER OFF)
    set(NHILL_BUILD_TESTS OFF)
endif()

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    # Partial aggregate initialisation of option structs is intentional.
    add_compile_options(-Wall -Wextra -Wpedantic -Wno-pedantic -Wno-missing-field-initializers)
    if(NHILL_WARNINGS_AS_ERRORS)
        add_compile_options(-Werror)
    endif()
endif()

if(NHILL_BUILD_TESTS)
    enable_testing()
endif()

# cpp-httplib: copy of the single header kept in third_party/ (version and digests in its
# README.md), used by the server and by the client's network tests on Linux. 3.0.1: replaces
# the distribution package, whose Ubuntu 24.04 version (0.14.3) has unfixed CVEs (risk R1).
if(UNIX AND NOT ANDROID)
    add_library(nhill_httplib INTERFACE)
    target_include_directories(nhill_httplib SYSTEM INTERFACE ${PROJECT_SOURCE_DIR}/third_party/cpp-httplib)
endif()

add_subdirectory(common)

if(NHILL_BUILD_SERVER)
    add_subdirectory(server)
endif()

if(NHILL_BUILD_CLIENT)
    add_subdirectory(client)
endif()

if(NHILL_BUILD_TESTS)
    add_subdirectory(tests)
elseif(NHILL_BUILD_KEYCHAIN_TEST AND NHILL_BUILD_CLIENT)
    if(NOT ANDROID)
        enable_testing()
    endif()
    add_subdirectory(tests/keychain)
endif()

include(cmake/NhillPackaging.cmake)
