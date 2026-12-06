include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

set(arena_asset_source "${CMAKE_CURRENT_LIST_DIR}/../assets")
set(arena_asset_output "${arena_output_dir}/bin/assets")
add_custom_command(
    OUTPUT "${arena_asset_output}/AtkinsonHyperlegible-Regular.ttf"
           "${arena_asset_output}/AtkinsonHyperlegible-OFL.txt"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${arena_asset_output}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${arena_asset_source}/AtkinsonHyperlegible-Regular.ttf"
        "${arena_asset_source}/AtkinsonHyperlegible-OFL.txt"
        "${arena_asset_output}"
    DEPENDS "${arena_asset_source}/AtkinsonHyperlegible-Regular.ttf"
            "${arena_asset_source}/AtkinsonHyperlegible-OFL.txt"
    VERBATIM
)
add_custom_target(arena_assets DEPENDS
    "${arena_asset_output}/AtkinsonHyperlegible-Regular.ttf"
    "${arena_asset_output}/AtkinsonHyperlegible-OFL.txt"
)
