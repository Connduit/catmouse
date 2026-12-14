add_executable(ArenaGame main.cpp config.cpp input.cpp match.cpp menu.cpp render.cpp)
arena_stage_runtime(ArenaGame)
target_link_libraries(ArenaGame PRIVATE arena_gameplay raylib)
add_dependencies(ArenaGame arena_assets)

add_custom_command(TARGET ArenaGame POST_BUILD
    COMMAND "${CMAKE_COMMAND}" "-Dexecutable=$<TARGET_FILE:ArenaGame>"
        "-Dmanifest=$<TARGET_FILE_DIR:ArenaGame>/ArenaGame.sha256"
        -P "${PROJECT_SOURCE_DIR}/cmake/WriteArenaManifest.cmake"
    VERBATIM
)
