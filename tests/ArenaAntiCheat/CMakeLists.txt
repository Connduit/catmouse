add_executable(arena_anticheat_tests integrity_tests.cpp)
target_link_libraries(arena_anticheat_tests PRIVATE arena_integrity arena_common)
arena_stage_runtime(arena_anticheat_tests)
add_test(NAME arena_anticheat_integrity COMMAND arena_anticheat_tests)
if(WIN32)
    set_tests_properties(arena_anticheat_integrity PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
endif()
