cmake_minimum_required(VERSION 3.16)
include_directories(../../include)
IF(MSVC)
add_definitions( "/wd4005 /wd4996 /nologo" )
ENDIF(MSVC)

add_executable(opengl main.cpp)
target_link_libraries(opengl image ogui demo GLUT::GLUT GLEW::GLEW OpenGL::GL)
