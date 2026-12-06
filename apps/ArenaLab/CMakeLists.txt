add_executable(ArenaLab main.cpp input.cpp render.cpp)
arena_stage_runtime(ArenaLab)
target_link_libraries(ArenaLab PRIVATE arena_sim raylib)
add_dependencies(ArenaLab arena_assets)
