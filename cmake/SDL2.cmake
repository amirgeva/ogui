# Locates SDL2 for the samples that need it and defines link_sdl2(<target>).
#
# An installed SDL2 is preferred: vcpkg (see vcpkg.json), a system package such as
# libsdl2-dev, or the official development package with the SDL environment variable
# pointing to it. Otherwise SDL2 is downloaded and built as a static library.

find_package(SDL2 CONFIG QUIET HINTS "$ENV{SDL}")
if(SDL2_FOUND)
  message(STATUS "Using SDL2 ${SDL2_VERSION} from ${SDL2_DIR}")
elseif(OGUI_FETCH_DEPENDENCIES)
  message(STATUS "SDL2 not found - downloading and building it")
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.tar.gz)
  FetchContent_MakeAvailable(SDL2)
else()
  message(FATAL_ERROR "SDL2 not found. Install it (vcpkg, libsdl2-dev, ...), set the SDL environment "
                      "variable to its location, or configure with -DOGUI_FETCH_DEPENDENCIES=ON.")
endif()

if(TARGET SDL2::SDL2)
  set(OGUI_SDL_TARGET SDL2::SDL2)
elseif(TARGET SDL2::SDL2-static)
  set(OGUI_SDL_TARGET SDL2::SDL2-static)
else()
  message(FATAL_ERROR "The SDL2 package in ${SDL2_DIR} is too old: it defines no CMake targets")
endif()

function(link_sdl2 target)
  # SDL2main must come before SDL2 for linkers that resolve symbols in order.
  if(TARGET SDL2::SDL2main)
    target_link_libraries(${target} SDL2::SDL2main)
  endif()
  target_link_libraries(${target} ${OGUI_SDL_TARGET})

  # Put SDL2.dll next to the executable on Windows.
  get_target_property(sdl_type ${OGUI_SDL_TARGET} TYPE)
  if(WIN32 AND sdl_type STREQUAL "SHARED_LIBRARY")
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
              $<TARGET_FILE:${OGUI_SDL_TARGET}> $<TARGET_FILE_DIR:${target}>)
  endif()
endfunction()
