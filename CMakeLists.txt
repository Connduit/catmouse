cmake_minimum_required(VERSION 3.24)
project(ArenaLab LANGUAGES C CXX)

option(ARENALAB_BUILD_GAME "Build the raylib client" ON)
option(ARENALAB_SECURITY_HARNESS "Enable controlled security scenarios in Debug builds" OFF)
include(CTest)

add_library(arena_sim src/entity.cpp src/player.cpp src/weapon.cpp src/simulation.cpp)
target_include_directories(arena_sim PUBLIC src)
target_compile_features(arena_sim PUBLIC cxx_std_20)
set_target_properties(arena_sim PROPERTIES CXX_EXTENSIONS OFF)

if(ARENALAB_SECURITY_HARNESS)
    target_sources(arena_sim PRIVATE $<$<CONFIG:Debug>:dev/security_harness.cpp>)
    target_include_directories(arena_sim PUBLIC $<$<CONFIG:Debug>:${CMAKE_CURRENT_SOURCE_DIR}/dev>)
    target_compile_definitions(arena_sim PUBLIC $<$<CONFIG:Debug>:ARENALAB_SECURITY_HARNESS>)
endif()

if(ARENALAB_BUILD_GAME)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
    add_executable(ArenaLab src/main.cpp src/input.cpp src/render.cpp)
    target_link_libraries(ArenaLab PRIVATE arena_sim raylib)
    if(ARENALAB_SECURITY_HARNESS)
        target_sources(ArenaLab PRIVATE $<$<CONFIG:Debug>:dev/security_overlay.cpp>)
    endif()
    add_custom_command(TARGET ArenaLab POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/AtkinsonHyperlegible-Regular.ttf"
            "$<TARGET_FILE_DIR:ArenaLab>/AtkinsonHyperlegible-Regular.ttf"
        VERBATIM
    )
    set_target_properties(ArenaLab PROPERTIES CXX_EXTENSIONS OFF)
endif()

if(BUILD_TESTING)
    add_executable(arena_tests tests/simulation_tests.cpp)
    target_link_libraries(arena_tests PRIVATE arena_sim)
    set_target_properties(arena_tests PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME arena_simulation COMMAND arena_tests)
    if(ARENALAB_SECURITY_HARNESS)
        target_sources(arena_tests PRIVATE $<$<CONFIG:Debug>:tests/security_harness_tests.cpp>)
        add_test(NAME arena_security_harness COMMAND arena_tests --security-harness
                 CONFIGURATIONS Debug)
    endif()
endif()
