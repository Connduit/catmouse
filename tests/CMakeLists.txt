set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${arena_output_dir}/tests")
set(CMAKE_PDB_OUTPUT_DIRECTORY "${arena_output_dir}/tests")

add_subdirectory(simulation)
if(ARENALAB_BUILD_SECURITY_LAB)
    add_subdirectory(ArenaCheat)
endif()
