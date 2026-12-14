if(ARENAGAME_BUILD_ARENACHEAT OR BUILD_TESTING)
    add_library(Memory
        src/memory/arena_game_layout.cpp
        src/memory/memory.cpp
        src/memory/signature_config.cpp
        src/process/process_manager.cpp
    )
    target_include_directories(Memory PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(Memory PUBLIC arena_common)
    target_link_libraries(Memory PRIVATE psapi)
endif()

if(ARENAGAME_BUILD_ARENACHEAT)
    add_executable(ArenaCheat
        src/main.cpp
        src/core/application.cpp
        src/esp/overlay.cpp
        src/game/game.cpp
        src/diagnostics/session_log.cpp
        src/features/aimbot.cpp
        src/features/feature_manager.cpp
        src/features/infinite_ammo.cpp
        src/features/infinite_health.cpp
        src/features/speed.cpp
        src/gui/menu.cpp
    )
    arena_stage_runtime(ArenaCheat)
    target_compile_features(ArenaCheat PRIVATE cxx_std_20)
    target_link_libraries(ArenaCheat PRIVATE raylib Memory user32 gdi32)
    if(MSVC)
        target_link_options(ArenaCheat PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    elseif(MINGW)
        target_link_options(ArenaCheat PRIVATE -mwindows)
    endif()
    add_dependencies(ArenaCheat arena_assets)
endif()
