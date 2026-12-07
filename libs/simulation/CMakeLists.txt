set(simulation_sources entity.cpp player.cpp simulation.cpp weapon.cpp)

add_library(arena_sim ${simulation_sources})
target_include_directories(arena_sim PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(arena_sim PUBLIC cxx_std_20)
target_link_libraries(arena_sim PUBLIC arena_common)

if(ARENALAB_BUILD_SECURITY_LAB AND (BUILD_TESTING OR ARENALAB_BUILD_ARENACHEAT))
    # The memory reader's private-state access stays out of the library linked into ArenaLab.
    add_library(arena_lab_sim ${simulation_sources})
    target_include_directories(arena_lab_sim PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(arena_lab_sim PUBLIC cxx_std_20)
    target_compile_definitions(arena_lab_sim PUBLIC ARENALAB_ENABLE_MEMORY_READER_ACCESS)
    target_link_libraries(arena_lab_sim PUBLIC arena_common)
endif()
