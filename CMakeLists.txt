cmake_minimum_required(VERSION 3.24)

project(SpaceInvaders
    VERSION 1.0
    LANGUAGES CXX
)

# Same standard the Visual Studio projects use for x64.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep every executable in one folder per configuration (build/bin/Debug, build/bin/Release).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(SPACE_INVADERS_BUILD_TESTS "Build the GameLogic unit tests (downloads GoogleTest)" ON)

# Compiler settings shared by all three projects (mirrors the .vcxproj settings).
add_library(project_options INTERFACE)
if(MSVC)
    target_compile_options(project_options INTERFACE /W3 /sdl /permissive- /utf-8)
    target_compile_definitions(project_options INTERFACE UNICODE _UNICODE)
endif()

add_subdirectory(GameLogic)
add_subdirectory(GameUI)

if(SPACE_INVADERS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(UnitTests)
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT GameUI)
