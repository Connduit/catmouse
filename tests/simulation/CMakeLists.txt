add_executable(arena_tests simulation_tests.cpp)
target_link_libraries(arena_tests PRIVATE arena_sim)
add_test(NAME arena_simulation COMMAND arena_tests)
