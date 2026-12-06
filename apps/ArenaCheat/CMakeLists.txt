add_library(arena_security_harness security_harness.cpp)
target_include_directories(arena_security_harness PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(arena_security_harness PUBLIC arena_lab_sim)

# Extract the memory reader into its own library so both ArenaCheat and the
# memory reader test can link it. It needs arena_security_harness (for the
# ARENALAB_SECURITY_HARNESS friend define and simulation types) and psapi on
# Windows (EnumProcessModules / GetModuleInformation / ReadProcessMemory).
add_library(arena_memory_reader arena_lab_memory_reader.cpp)
target_include_directories(arena_memory_reader PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(arena_memory_reader PUBLIC arena_security_harness)
if(WIN32)
    target_link_libraries(arena_memory_reader PUBLIC psapi)
endif()

add_executable(ArenaLabSecurityLab main.cpp)
arena_stage_runtime(ArenaLabSecurityLab)
target_link_libraries(ArenaLabSecurityLab PRIVATE arena_security_harness)

if(ARENALAB_BUILD_ARENACHEAT)
    add_executable(ArenaCheat arena_cheat.cpp arena_cheat_session.cpp arena_lab_monitor.cpp)
    arena_stage_runtime(ArenaCheat)
    target_link_libraries(ArenaCheat PRIVATE arena_memory_reader arena_security_harness raylib)
    if(MSVC)
        target_link_options(ArenaCheat PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    elseif(MINGW)
        target_link_options(ArenaCheat PRIVATE -mwindows)
    endif()
    add_dependencies(ArenaCheat arena_assets)
endif()
