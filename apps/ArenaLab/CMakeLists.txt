add_executable(ArenaLab main.cpp input.cpp render.cpp)
target_link_libraries(ArenaLab PRIVATE arena_sim raylib)
add_dependencies(ArenaLab arena_assets)
