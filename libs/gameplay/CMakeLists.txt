set(simulation_sources entity.cpp player.cpp arena_world.cpp weapon.cpp)

add_library(arena_sim ${simulation_sources})
target_include_directories(arena_sim PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(arena_sim PUBLIC cxx_std_20)
target_link_libraries(arena_sim PUBLIC arena_common)

if(ARENAGAME_BUILD_SECURITY_LAB AND (BUILD_TESTING OR ARENAGAME_BUILD_ARENACHEAT))
    # The memory reader's private-state access stays out of the library linked into ArenaGame.
    add_library(arena_game_sim ${simulation_sources})
    target_include_directories(arena_game_sim PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(arena_game_sim PUBLIC cxx_std_20)
    target_compile_definitions(arena_game_sim PUBLIC ARENAGAME_ENABLE_MEMORY_READER_ACCESS)
    target_link_libraries(arena_game_sim PUBLIC arena_common)
endif()
