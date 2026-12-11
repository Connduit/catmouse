cmake_minimum_required(VERSION 3.24)
project(ArenaGame LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "ArenaGame requires a Windows target.")
endif()

get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build configuration" FORCE)
endif()

option(ARENAGAME_BUILD_ANTICHEAT "Build ArenaAntiCheat" ON)
option(ARENAGAME_BUILD_GAME "Build ArenaGame" ON)
option(ARENAGAME_BUILD_SECURITY_LAB "Enable ArenaCheat and its memory reader tests" ON)
option(ARENAGAME_BUILD_ARENACHEAT "Build the ArenaCheat GUI when development tools are enabled" ON)
set(ARENAGAME_OUTPUT_ROOT "${CMAKE_BINARY_DIR}" CACHE PATH "Parent directory for configuration artifacts")

set(CMAKE_CXX_EXTENSIONS OFF)
set(arena_output_dir "${ARENAGAME_OUTPUT_ROOT}/$<CONFIG>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${arena_output_dir}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${arena_output_dir}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${arena_output_dir}/lib")
set(CMAKE_PDB_OUTPUT_DIRECTORY "${arena_output_dir}/bin")
# Let each target use its own intermediate directory for compiler PDBs.
# A shared /Fd path collides when Visual Studio builds targets in parallel.

include(CTest)
include(cmake/Runtime.cmake)
if(ARENAGAME_BUILD_ANTICHEAT OR ARENAGAME_BUILD_GAME OR (ARENAGAME_BUILD_SECURITY_LAB AND ARENAGAME_BUILD_ARENACHEAT))
    enable_language(C)
    include(cmake/Raylib.cmake)
endif()

add_subdirectory(libs/common)
add_subdirectory(libs/simulation)
if(ARENAGAME_BUILD_GAME)
    add_subdirectory(apps/ArenaGame)
endif()
if(ARENAGAME_BUILD_SECURITY_LAB)
    add_subdirectory(apps/ArenaCheat)
endif()
if(ARENAGAME_BUILD_ANTICHEAT)
    add_subdirectory(apps/ArenaAntiCheat)
endif()
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
