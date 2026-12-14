set(gameplay_sources arena_world.cpp entity.cpp player.cpp weapon.cpp)

add_library(arena_gameplay ${gameplay_sources})
target_include_directories(arena_gameplay PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(arena_gameplay PUBLIC cxx_std_20)
target_link_libraries(arena_gameplay PUBLIC arena_common)

if(ARENAGAME_BUILD_SECURITY_LAB AND (BUILD_TESTING OR ARENAGAME_BUILD_ARENACHEAT))
    # The memory reader's private-state access stays out of the library linked into ArenaGame.
    add_library(arena_gameplay_reader ${gameplay_sources})
    target_include_directories(arena_gameplay_reader PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(arena_gameplay_reader PUBLIC cxx_std_20)
    target_compile_definitions(arena_gameplay_reader PUBLIC ARENAGAME_ENABLE_MEMORY_READER_ACCESS)
    target_link_libraries(arena_gameplay_reader PUBLIC arena_common)
endif()
