add_executable(ArenaLab main.cpp input.cpp render.cpp)
arena_stage_runtime(ArenaLab)
target_link_libraries(ArenaLab PRIVATE arena_sim raylib)
add_dependencies(ArenaLab arena_assets)

add_custom_command(TARGET ArenaLab POST_BUILD
    COMMAND "${CMAKE_COMMAND}" "-Dexecutable=$<TARGET_FILE:ArenaLab>"
        "-Dmanifest=$<TARGET_FILE_DIR:ArenaLab>/ArenaLab.sha256"
        -P "${PROJECT_SOURCE_DIR}/cmake/WriteArenaManifest.cmake"
    VERBATIM
)
