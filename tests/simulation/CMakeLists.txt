add_executable(arena_tests simulation_tests.cpp)
arena_stage_runtime(arena_tests)
target_link_libraries(arena_tests PRIVATE arena_sim)
add_test(NAME arena_simulation COMMAND arena_tests)

if(WIN32)
    set_tests_properties(arena_simulation PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
endif()
