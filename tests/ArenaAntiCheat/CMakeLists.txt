add_executable(arena_anticheat_tests integrity_tests.cpp)
target_link_libraries(arena_anticheat_tests PRIVATE arena_integrity arena_common)
arena_stage_runtime(arena_anticheat_tests)
add_test(NAME arena_anticheat_integrity COMMAND arena_anticheat_tests)
if(WIN32)
    set_tests_properties(arena_anticheat_integrity PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
endif()

add_executable(arena_runtime_tests runtime_checks_tests.cpp)
target_link_libraries(arena_runtime_tests PRIVATE arena_integrity arena_sim)
arena_stage_runtime(arena_runtime_tests)
add_test(NAME arena_anticheat_runtime COMMAND arena_runtime_tests)
if(WIN32)
    set_tests_properties(arena_anticheat_runtime PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
endif()

add_executable(arena_behavior_tests behavior_tests.cpp)
target_link_libraries(arena_behavior_tests PRIVATE arena_integrity)
arena_stage_runtime(arena_behavior_tests)
add_test(NAME arena_anticheat_behavior COMMAND arena_behavior_tests)
if(WIN32)
    set_tests_properties(arena_anticheat_behavior PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
endif()
