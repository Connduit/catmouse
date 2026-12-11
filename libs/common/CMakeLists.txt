add_library(arena_common INTERFACE)
target_include_directories(arena_common INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

if(ARENAGAME_BUILD_ANTICHEAT OR (ARENAGAME_BUILD_SECURITY_LAB AND ARENAGAME_BUILD_ARENACHEAT))
    add_library(arena_process_monitor STATIC arena_game_monitor.cpp)
    target_link_libraries(arena_process_monitor PUBLIC arena_common)
    target_compile_features(arena_process_monitor PUBLIC cxx_std_20)
endif()
