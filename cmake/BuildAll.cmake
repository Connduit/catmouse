cmake_minimum_required(VERSION 3.24)

set(usage [=[
Usage: cmake -P build-all.cmake [-- COMPONENT ...]

  debug           Debug ArenaLab, ArenaCheat, and standalone lab
  release         Release ArenaLab, ArenaCheat, and standalone lab
  security-lab    ArenaCheat GUI and standalone simulation lab
  arena-cheat      ArenaCheat GUI only
  standalone-lab  Standalone simulation lab only
  --help          Show this help

Without components, build all executables.
]=])

set(default_components debug release)
set(valid_components ${default_components} security-lab arena-cheat standalone-lab)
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
if("debug" IN_LIST components)
    list(REMOVE_ITEM components security-lab arena-cheat standalone-lab)
elseif("security-lab" IN_LIST components)
    list(REMOVE_ITEM components arena-cheat standalone-lab)
endif()

set(repo "${CMAKE_CURRENT_LIST_DIR}/..")
if("$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "")
    set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} 4)
endif()

function(build_component component config)
    cmake_parse_arguments(PARSE_ARGV 2 settings "" "" "TARGETS")
    set(output "${repo}/build/${config}/intermediate")
    message(STATUS "Building ${component} (${config})")

    set(build_graphics ON)
    if(component STREQUAL "standalone-lab")
        set(build_graphics OFF)
    endif()
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${repo}" -B "${output}"
            "-DCMAKE_BUILD_TYPE=${config}" "-DCMAKE_CONFIGURATION_TYPES=${config}"
            "-DARENALAB_OUTPUT_ROOT=${repo}/build" -DBUILD_TESTING=OFF
            "-DARENALAB_BUILD_GAME=${build_graphics}" -DARENALAB_BUILD_SECURITY_LAB=ON
            "-DARENALAB_BUILD_ARENACHEAT=${build_graphics}"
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
        build_component(debug Debug)
    elseif(component STREQUAL "release")
        build_component(release Release)
    elseif(component STREQUAL "security-lab")
        build_component(security-lab Debug TARGETS ArenaCheat ArenaLabSecurityLab)
    elseif(component STREQUAL "arena-cheat")
        build_component(arena-cheat Debug TARGETS ArenaCheat)
    elseif(component STREQUAL "standalone-lab")
        build_component(standalone-lab Debug TARGETS ArenaLabSecurityLab)
    endif()
endforeach()
