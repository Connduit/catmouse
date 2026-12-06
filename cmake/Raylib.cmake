include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

function(arena_copy_hud_font target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../assets/AtkinsonHyperlegible-Regular.ttf"
            "$<TARGET_FILE_DIR:${target}>/AtkinsonHyperlegible-Regular.ttf"
        VERBATIM
    )
endfunction()
