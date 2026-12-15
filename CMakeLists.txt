# Author : Claude Code
cmake_minimum_required(VERSION 3.16)
project(BossBattle CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

file(GLOB BOSSBATTLE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(BossBattle ${BOSSBATTLE_SOURCES})

# ルートの自作 time.h が <time.h> を上書きするため、ルートを -I に加えない
target_link_libraries(BossBattle PRIVATE SDL2::SDL2 OpenGL::GL)
target_compile_options(BossBattle PRIVATE -Wno-invalid-source-encoding -Wno-deprecated-declarations)
target_compile_definitions(BossBattle PRIVATE GL_SILENCE_DEPRECATION)
