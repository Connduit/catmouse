cmake_minimum_required(VERSION 3.24)

set(usage [=[
Usage: cmake -P build-all.cmake [-- COMPONENT ...]

  debug           Debug ArenaLab
  release         Release ArenaLab
  security-lab    ArenaCheat GUI and standalone simulation lab
  arena-cheat      ArenaCheat GUI only
  standalone-lab  Standalone simulation lab only
  --help          Show this help

Without components, build all executables.
]=])

set(default_components debug security-lab release)
set(valid_components ${default_components} arena-cheat standalone-lab)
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
        list(APPEND components "${argument}")
    elseif(argument STREQUAL "--")
        set(read_components TRUE)
    endif()
endforeach()
if(NOT components)
    set(components ${default_components})
endif()
list(REMOVE_DUPLICATES components)
if("security-lab" IN_LIST components)
    list(REMOVE_ITEM components arena-cheat standalone-lab)
endif()

set(repo "${CMAKE_CURRENT_LIST_DIR}/..")
if("$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "")
    set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} 4)
endif()

function(build_component component directory config)
    cmake_parse_arguments(PARSE_ARGV 3 settings "" "" "OPTIONS;TARGETS")
    set(output "${repo}/build/${directory}")
    message(STATUS "Building ${component} (${config})")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${repo}" -B "${output}"
            "-DCMAKE_BUILD_TYPE=${config}" "-DCMAKE_CONFIGURATION_TYPES=${config}"
            -DBUILD_TESTING=OFF ${settings_OPTIONS}
        COMMAND_ERROR_IS_FATAL ANY
    )
    if(settings_TARGETS)
        set(target_args --target ${settings_TARGETS})
    endif()
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --build "${output}" --config "${config}" ${target_args}
        COMMAND_ERROR_IS_FATAL ANY
    )
endfunction()

foreach(component IN LISTS components)
    if(component STREQUAL "debug")
        build_component(debug debug-game Debug
            OPTIONS -DARENALAB_BUILD_GAME=ON -DARENALAB_BUILD_SECURITY_LAB=OFF TARGETS ArenaLab)
    elseif(component STREQUAL "release")
        build_component(release release Release
            OPTIONS -DARENALAB_BUILD_GAME=ON -DARENALAB_BUILD_SECURITY_LAB=OFF TARGETS ArenaLab)
    elseif(component STREQUAL "security-lab")
        build_component(security-lab tools Debug OPTIONS -DARENALAB_BUILD_GAME=OFF -DARENALAB_BUILD_SECURITY_LAB=ON -DARENALAB_BUILD_ARENACHEAT=ON)
    elseif(component STREQUAL "arena-cheat")
        build_component(arena-cheat tools Debug
            OPTIONS -DARENALAB_BUILD_GAME=OFF -DARENALAB_BUILD_SECURITY_LAB=ON -DARENALAB_BUILD_ARENACHEAT=ON TARGETS ArenaCheat)
    elseif(component STREQUAL "standalone-lab")
        build_component(standalone-lab tools Debug
            OPTIONS -DARENALAB_BUILD_GAME=OFF -DARENALAB_BUILD_SECURITY_LAB=ON -DARENALAB_BUILD_ARENACHEAT=OFF TARGETS ArenaLabSecurityLab)
    endif()
endforeach()
