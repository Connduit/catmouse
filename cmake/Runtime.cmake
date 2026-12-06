function(arena_msvc_runtime output debug)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP ON)
    set(CMAKE_INSTALL_DEBUG_LIBRARIES ${debug})
    set(CMAKE_INSTALL_DEBUG_LIBRARIES_ONLY ${debug})
    if(debug)
        set(CMAKE_INSTALL_UCRT_LIBRARIES ON)
    endif()
    include(InstallRequiredSystemLibraries)
    set(${output} "${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}" PARENT_SCOPE)
endfunction()

if(WIN32)
    if(MSVC)
        arena_msvc_runtime(release_runtime OFF)
        arena_msvc_runtime(debug_runtime ON)
        set(runtime_files "$<IF:$<CONFIG:Debug>,${debug_runtime},${release_runtime}>")
    elseif(MINGW)
        foreach(dll IN ITEMS libgcc_s_seh-1.dll libgcc_s_dw2-1.dll libgcc_s_sjlj-1.dll
                             libstdc++-6.dll libwinpthread-1.dll)
            execute_process(
                COMMAND "${CMAKE_CXX_COMPILER}" "-print-file-name=${dll}"
                RESULT_VARIABLE status
                OUTPUT_VARIABLE path
                OUTPUT_STRIP_TRAILING_WHITESPACE
            )
            if(status EQUAL 0 AND IS_ABSOLUTE "${path}" AND EXISTS "${path}")
                list(APPEND runtime_files "${path}")
            endif()
        endforeach()
    endif()

    add_custom_target(arena_runtime
        COMMAND "${CMAKE_COMMAND}" "-Ddestination=${arena_output_dir}/bin"
            "-Druntime_files=${runtime_files}" -P "${CMAKE_CURRENT_LIST_DIR}/CopyRuntime.cmake"
        VERBATIM
    )
endif()

function(arena_stage_runtime target)
    if(TARGET arena_runtime)
        add_dependencies(${target} arena_runtime)
    endif()
endfunction()
