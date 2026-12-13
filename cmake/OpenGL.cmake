# Locates the libraries of the OpenGL sample, and provides them as the targets OpenGL::GL, GLEW::GLEW
# and GLUT::GLUT.
#
# Installed copies of GLEW and freeglut are preferred: vcpkg (see vcpkg.json) or system packages such
# as libglew-dev and freeglut3-dev. Otherwise they are downloaded and built as static libraries.

find_package(OpenGL REQUIRED)
find_package(GLEW QUIET)
find_package(GLUT QUIET)

foreach(lib GLEW GLUT)
  if(TARGET ${lib}::${lib})
    message(STATUS "Using installed ${lib}")
  elseif(OGUI_FETCH_DEPENDENCIES)
    message(STATUS "${lib} not found - downloading and building it")
  else()
    message(FATAL_ERROR "${lib} not found. Install GLEW and freeglut (vcpkg, libglew-dev and freeglut3-dev, ...) "
                        "or configure with -DOGUI_FETCH_DEPENDENCIES=ON.")
  endif()
endforeach()

if(NOT TARGET GLEW::GLEW)
  FetchContent_Declare(glew
    URL https://github.com/nigels-com/glew/releases/download/glew-2.3.1/glew-2.3.1.tgz)
  # This only downloads, because the build script of GLEW is in a sub folder. A single source file is enough.
  FetchContent_MakeAvailable(glew)
  add_library(ogui_glew STATIC ${glew_SOURCE_DIR}/src/glew.c)
  target_include_directories(ogui_glew PUBLIC ${glew_SOURCE_DIR}/include)
  target_compile_definitions(ogui_glew PUBLIC GLEW_STATIC)
  target_link_libraries(ogui_glew PUBLIC OpenGL::GL)
  add_library(GLEW::GLEW ALIAS ogui_glew)
endif()

if(NOT TARGET GLUT::GLUT)
  set(FREEGLUT_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(FREEGLUT_BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
  set(FREEGLUT_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(freeglut
    URL https://github.com/FreeGLUTProject/freeglut/releases/download/v3.8.0/freeglut-3.8.0.tar.gz)
  FetchContent_MakeAvailable(freeglut)
  target_include_directories(freeglut_static INTERFACE $<BUILD_INTERFACE:${freeglut_SOURCE_DIR}/include>)
  # Without this the header makes Visual C++ look for the library by a file name that does not match
  target_compile_definitions(freeglut_static PUBLIC FREEGLUT_LIB_PRAGMAS=0)
  add_library(GLUT::GLUT ALIAS freeglut_static)
endif()
