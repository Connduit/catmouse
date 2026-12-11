cmake_minimum_required(VERSION 3.24)

set(usage [=[
Usage: cmake -P build-all.cmake [-- COMPONENT ...]

  debug           Debug ArenaGame, ArenaCheat, and ArenaAntiCheat
  release         Release ArenaGame, ArenaCheat, and ArenaAntiCheat
  security-lab    Alias for arena-cheat
  arena-anticheat ArenaAntiCheat GUI only
  arena-cheat      ArenaCheat GUI only
  --help          Show this help

Without components, build all executables.
]=])

set(default_components debug release)
set(valid_components ${default_components} security-lab arena-cheat arena-anticheat)
set(components)
set(read_components FALSE)
math(EXPR last_argument "${CMAKE_ARGC} - 1")
foreach(index RANGE 1 ${last_argument})
    set(argument "${CMAKE_ARGV${index}}")
    if(read_components)
        if(argument STREQUAL "--help")
            message("${usage}")
            return()
        endif()
        if(NOT argument IN_LIST valid_components)
            message(FATAL_ERROR "Unknown component '${argument}'.\n${usage}")
        endif()
        if(argument STREQUAL "security-lab")
            set(argument arena-cheat)
        endif()
        list(APPEND components "${argument}")
    elseif(argument STREQUAL "--")
        set(read_components TRUE)
    endif()
endforeach()
if(NOT components)
    set(components ${default_components})
endif()
list(REMOVE_DUPLICATES components)
if("debug" IN_LIST components)
    list(REMOVE_ITEM components arena-cheat arena-anticheat)
endif()

set(repo "${CMAKE_CURRENT_LIST_DIR}/..")
if("$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "")
    set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} 4)
endif()

function(build_component component preset)
    message(STATUS "Building ${component} with the ${preset} preset")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" --preset "${preset}" -DBUILD_TESTING=OFF
        WORKING_DIRECTORY "${repo}"
        COMMAND_ERROR_IS_FATAL ANY
    )
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --build --preset "${preset}" --target ${ARGN}
        WORKING_DIRECTORY "${repo}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endfunction()

foreach(component IN LISTS components)
    if(component STREQUAL "debug")
        build_component(debug debug ArenaGame ArenaCheat ArenaAntiCheat)
    elseif(component STREQUAL "release")
        build_component(release release ArenaGame ArenaCheat ArenaAntiCheat)
    elseif(component STREQUAL "arena-anticheat")
        build_component(arena-anticheat debug ArenaAntiCheat)
    elseif(component STREQUAL "arena-cheat")
        build_component(arena-cheat debug ArenaCheat)
    endif()
endforeach()
