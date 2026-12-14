add_executable(arena_memory_tests
    memory_reader_tests.cpp
    "${PROJECT_SOURCE_DIR}/apps/ArenaCheat/src/game/game.cpp"
)
arena_stage_runtime(arena_memory_tests)
target_link_libraries(arena_memory_tests PRIVATE Memory arena_gameplay)
add_test(NAME arena_memory_reader COMMAND arena_memory_tests)

set_tests_properties(arena_memory_reader PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
