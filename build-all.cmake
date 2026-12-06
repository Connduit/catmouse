cmake_minimum_required(VERSION 3.24)

set(usage [=[
Usage: cmake -P build-all.cmake [-- COMPONENT ...]

  live-game       Debug ArenaLab with the live-test connection
  release         Release ArenaLab
  arena-test      Live-game testing tool only
  standalone-lab  Standalone simulation lab only
  security-lab    Both development tools and the full lab tests
  --help          Show this help

Without components, build and test everything.
]=])

set(default_components live-game security-lab release)
set(valid_components ${default_components} arena-test standalone-lab)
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
    list(REMOVE_ITEM components arena-test standalone-lab)
endif()

set(repo "${CMAKE_CURRENT_LIST_DIR}")
if("$ENV{CMAKE_BUILD_PARALLEL_LEVEL}" STREQUAL "")
    set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} 4)
endif()

function(build_component component directory source config)
    cmake_parse_arguments(PARSE_ARGV 4 settings "NO_TESTS" "" "TARGETS;OPTIONS")
    set(output "${repo}/build/${directory}")
    message(STATUS "Building ${component} (${config})")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${repo}/${source}" -B "${output}"
            "-DCMAKE_BUILD_TYPE=${config}" -DBUILD_TESTING=ON ${settings_OPTIONS}
        COMMAND_ERROR_IS_FATAL ANY
    )
    if(settings_TARGETS)
        set(target_args --target ${settings_TARGETS})
    endif()
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --build "${output}" --config "${config}" ${target_args}
        COMMAND_ERROR_IS_FATAL ANY
    )
    if(NOT settings_NO_TESTS)
        execute_process(
            COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${output}" -C "${config}"
                --output-on-failure --no-tests=error
            COMMAND_ERROR_IS_FATAL ANY
        )
    endif()
endfunction()

foreach(component IN LISTS components)
    if(component STREQUAL "live-game")
        build_component(live-game live-game . Debug
            OPTIONS -DARENALAB_BUILD_GAME=ON -DARENALAB_LIVE_TEST=ON)
    elseif(component STREQUAL "release")
        build_component(release release . Release
            OPTIONS -DARENALAB_BUILD_GAME=ON -DARENALAB_LIVE_TEST=OFF)
    elseif(component STREQUAL "security-lab")
        build_component(security-lab security-lab dev Debug)
    elseif(component STREQUAL "arena-test")
        build_component(arena-test security-lab dev Debug TARGETS ArenaTest NO_TESTS)
    elseif(component STREQUAL "standalone-lab")
        build_component(standalone-lab security-lab dev Debug
            TARGETS ArenaLabSecurityLab arena_security_tests)
    endif()
endforeach()
