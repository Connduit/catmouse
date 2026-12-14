add_executable(arena_gameplay_tests gameplay_tests.cpp)
arena_stage_runtime(arena_gameplay_tests)
target_link_libraries(arena_gameplay_tests PRIVATE arena_gameplay)
add_test(NAME arena_gameplay COMMAND arena_gameplay_tests)

set_tests_properties(arena_gameplay PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
