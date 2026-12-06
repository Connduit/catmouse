cmake_minimum_required(VERSION 3.16)
project(aimtrainer_anticheat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AIMTRAINER_BUILD_GAME  "Build the SDL2 game"          ON)
option(AIMTRAINER_BUILD_TESTS "Build the anti-cheat tests"   ON)
option(AIMTRAINER_FETCH_SDL   "Download and build SDL2 instead of using a system install" OFF)

find_package(Threads REQUIRED)

# ---- anti-cheat library (no SDL dependency) ----
if(WIN32)
  set(AC_PLATFORM_SRC src/anticheat/input_monitor_win32.cpp)
else()
  set(AC_PLATFORM_SRC src/anticheat/input_monitor_stub.cpp)  # Linux/macOS: provenance check not implemented yet
endif()

add_library(anticheat STATIC src/anticheat/anticheat.cpp ${AC_PLATFORM_SRC})
target_include_directories(anticheat PUBLIC src)
target_link_libraries(anticheat PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(anticheat PRIVATE /W4)
else()
  target_compile_options(anticheat PRIVATE -Wall -Wextra)
endif()

# ---- tests ----
if(AIMTRAINER_BUILD_TESTS)
  enable_testing()
  add_executable(test_anticheat tests/test_anticheat.cpp)
  target_link_libraries(test_anticheat PRIVATE anticheat)
  add_test(NAME anticheat COMMAND test_anticheat)
endif()

# ---- game ----
if(AIMTRAINER_BUILD_GAME)
  if(AIMTRAINER_FETCH_SDL)
    include(FetchContent)
    FetchContent_Declare(SDL2
      URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.tar.gz)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)  # static SDL: no SDL2.dll to copy next to the exe
    set(SDL_STATIC ON  CACHE BOOL "" FORCE)
    set(SDL_TEST   OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(SDL2)
  else()
    find_package(SDL2 REQUIRED CONFIG)
  endif()

  add_executable(aimtrainer src/game/main.cpp)
  target_link_libraries(aimtrainer PRIVATE anticheat)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(aimtrainer PRIVATE SDL2::SDL2main)
  endif()
  if(TARGET SDL2::SDL2)
    target_link_libraries(aimtrainer PRIVATE SDL2::SDL2)
  elseif(TARGET SDL2::SDL2-static)
    target_link_libraries(aimtrainer PRIVATE SDL2::SDL2-static)
  else()  # very old SDL2 packages only set variables
    target_include_directories(aimtrainer PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(aimtrainer PRIVATE ${SDL2_LIBRARIES})
  endif()
endif()
