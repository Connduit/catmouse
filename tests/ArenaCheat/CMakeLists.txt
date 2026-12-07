set(arena_cheat_source_dir "${PROJECT_SOURCE_DIR}/apps/ArenaCheat")
add_library(arena_security_harness "${arena_cheat_source_dir}/security_harness.cpp")
target_include_directories(arena_security_harness PUBLIC "${arena_cheat_source_dir}")
target_link_libraries(arena_security_harness PUBLIC arena_lab_sim)

add_executable(arena_security_tests security_harness_tests.cpp)
arena_stage_runtime(arena_security_tests)
target_link_libraries(arena_security_tests PRIVATE arena_security_harness)
add_test(NAME arena_security_harness COMMAND arena_security_tests)

add_executable(arena_memory_tests memory_reader_tests.cpp)
arena_stage_runtime(arena_memory_tests)
target_link_libraries(arena_memory_tests PRIVATE arena_memory_reader)
add_test(NAME arena_memory_reader COMMAND arena_memory_tests)

if(WIN32)
    set_tests_properties(arena_security_harness arena_memory_reader PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${arena_output_dir}/bin")
endif()
