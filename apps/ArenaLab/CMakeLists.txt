add_executable(ArenaLab main.cpp input.cpp render.cpp)
target_link_libraries(ArenaLab PRIVATE arena_sim raylib)
arena_copy_hud_font(ArenaLab)
