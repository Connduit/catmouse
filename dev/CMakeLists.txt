cmake_minimum_required(VERSION 3.24)
project(ArenaLabSecurityLab LANGUAGES CXX)

if(CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_CONFIGURATION_TYPES Debug CACHE STRING "Security lab configuration" FORCE)
elseif(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Security lab configuration" FORCE)
elseif(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(FATAL_ERROR "The standalone ArenaLab security lab supports Debug only.")
endif()

include(CTest)
option(ARENALAB_BUILD_ARENATEST "Build the graphical live-game testing tool" ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(arena_lab_sim
    ../src/entity.cpp
    ../src/player.cpp
    ../src/simulation.cpp
    ../src/weapon.cpp
    security_harness.cpp
)
target_include_directories(arena_lab_sim PUBLIC . ../src)
target_compile_features(arena_lab_sim PUBLIC cxx_std_20)
target_compile_definitions(arena_lab_sim PUBLIC ARENALAB_SECURITY_HARNESS)

add_executable(ArenaLabSecurityLab main.cpp)
target_link_libraries(ArenaLabSecurityLab PRIVATE arena_lab_sim)

if(ARENALAB_BUILD_ARENATEST)
    enable_language(C)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
    add_executable(ArenaTest arena_test.cpp local_socket.cpp)
    target_compile_features(ArenaTest PRIVATE cxx_std_20)
    target_link_libraries(ArenaTest PRIVATE raylib)
    if(WIN32)
        target_link_libraries(ArenaTest PRIVATE ws2_32)
        if(MSVC)
            target_link_options(ArenaTest PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
        elseif(MINGW)
            target_link_options(ArenaTest PRIVATE -mwindows)
        endif()
    endif()
    add_custom_command(TARGET ArenaTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/../assets/AtkinsonHyperlegible-Regular.ttf"
            "$<TARGET_FILE_DIR:ArenaTest>/AtkinsonHyperlegible-Regular.ttf"
        VERBATIM
    )
endif()

if(BUILD_TESTING)
    add_executable(arena_security_tests ../tests/security_harness_tests.cpp)
    target_link_libraries(arena_security_tests PRIVATE arena_lab_sim)
    add_test(NAME arena_security_harness COMMAND arena_security_tests)
    add_test(NAME arena_security_lab_cli COMMAND ArenaLabSecurityLab --infinite-health --infinite-ammo)
    set_tests_properties(arena_security_lab_cli PROPERTIES
        PASS_REGULAR_EXPRESSION "Infinite health: ON[\r\n]+Infinite ammunition: ON")
endif()
