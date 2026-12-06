cmake_minimum_required(VERSION 3.24)

set(usage [=[
Usage: cmake -P build-all.cmake [-- COMPONENT ...]

  debug           Debug ArenaLab
  release         Release ArenaLab
  security-lab    Standalone simulation lab
  standalone-lab  Alias for security-lab
  --help          Show this help

Without components, build all executables.
]=])

set(default_components debug security-lab release)
set(valid_components ${default_components} standalone-lab)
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
        if(argument STREQUAL "standalone-lab")
            set(argument security-lab)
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

set(repo "${CMAKE_CURRENT_LIST_DIR}")
if("$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "")
    set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} 4)
endif()

function(build_component component directory source config)
    cmake_parse_arguments(PARSE_ARGV 4 settings "" "" "OPTIONS")
    set(output "${repo}/build/${directory}")
    message(STATUS "Building ${component} (${config})")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${repo}/${source}" -B "${output}"
            "-DCMAKE_BUILD_TYPE=${config}" -DBUILD_TESTING=OFF ${settings_OPTIONS}
        COMMAND_ERROR_IS_FATAL ANY
    )
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --build "${output}" --config "${config}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endfunction()

foreach(component IN LISTS components)
    if(component STREQUAL "debug")
        build_component(debug debug . Debug OPTIONS -DARENALAB_BUILD_GAME=ON)
    elseif(component STREQUAL "release")
        build_component(release release . Release OPTIONS -DARENALAB_BUILD_GAME=ON)
    elseif(component STREQUAL "security-lab")
        build_component(security-lab security-lab dev Debug)
    endif()
endforeach()
