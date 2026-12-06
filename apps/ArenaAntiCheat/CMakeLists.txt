add_library(arena_integrity STATIC integrity.cpp)
target_include_directories(arena_integrity PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(arena_integrity PUBLIC cxx_std_20)

add_executable(ArenaAntiCheat main.cpp)
target_link_libraries(ArenaAntiCheat PRIVATE arena_integrity arena_process_monitor raylib)
arena_stage_runtime(ArenaAntiCheat)
add_dependencies(ArenaAntiCheat arena_assets)
