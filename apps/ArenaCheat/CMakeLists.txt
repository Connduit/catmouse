if(ARENALAB_BUILD_ARENACHEAT OR BUILD_TESTING)
    add_library(arena_memory_reader src/backend/memory/arena_lab_memory_reader.cpp)
    target_include_directories(arena_memory_reader PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(arena_memory_reader PUBLIC arena_lab_sim)
    if(WIN32)
        target_link_libraries(arena_memory_reader PRIVATE psapi)
    endif()
endif()

if(ARENALAB_BUILD_ARENACHEAT)
    add_executable(ArenaCheat
        src/main.cpp
        src/core/application.cpp
        src/diagnostics/session_log.cpp
        src/features/live_game_session.cpp
        src/gui/menu.cpp
        src/target/arena_lab_target.cpp
    )
    arena_stage_runtime(ArenaCheat)
    target_compile_features(ArenaCheat PRIVATE cxx_std_20)
    target_link_libraries(ArenaCheat PRIVATE raylib arena_memory_reader)
    if(MSVC)
        target_link_options(ArenaCheat PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    elseif(MINGW)
        target_link_options(ArenaCheat PRIVATE -mwindows)
    endif()
    add_dependencies(ArenaCheat arena_assets)
endif()
