cmake_minimum_required(VERSION 3.16)
include_directories(../../include)
IF(MSVC)
add_definitions( "/wd4005 /wd4996 /nologo" )
ENDIF(MSVC)

add_executable(balance main.cpp scene.cpp)
target_link_libraries(balance image ogui demo)
link_sdl2(balance)
