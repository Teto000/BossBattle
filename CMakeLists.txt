# Author : Claude Code
cmake_minimum_required(VERSION 3.16)
project(BossBattle CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT EMSCRIPTEN)
	find_package(SDL2 CONFIG REQUIRED)
	find_package(OpenGL REQUIRED)
endif()

file(GLOB_RECURSE BOSSBATTLE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_executable(BossBattle ${BOSSBATTLE_SOURCES})

# ルートは dx9_compat/ と third_party/ の参照用(<time.h> を上書きしないよう、自作は timer.h にしている)
set(BB_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(BossBattle PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR} ${BB_SRC}
	${BB_SRC}/core ${BB_SRC}/input ${BB_SRC}/scene ${BB_SRC}/camera
	${BB_SRC}/object ${BB_SRC}/game ${BB_SRC}/ui)
if(EMSCRIPTEN)
	# SDL2はEmscriptenのport(--use-port=sdl2)を使う。GLはWebGL2(GLES3)
	target_compile_options(BossBattle PRIVATE --use-port=sdl2)
	target_link_options(BossBattle PRIVATE
		--use-port=sdl2
		-sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
		-sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576
		"SHELL:--preload-file ${CMAKE_CURRENT_SOURCE_DIR}/data@/data"
		"SHELL:--exclude-file *.DS_Store"
		"SHELL:--exclude-file */data/README.md"
		"SHELL:--exclude-file */data/MODEL/*backup_*"
		"SHELL:--exclude-file */data/MODEL/*texture_test/*"
		-sINVOKE_RUN=0 -sEXPORTED_RUNTIME_METHODS=callMain
		"SHELL:--shell-file ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html")
	set_property(TARGET BossBattle APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
	set(CMAKE_EXECUTABLE_SUFFIX ".html")
else()
	target_link_libraries(BossBattle PRIVATE SDL2::SDL2 OpenGL::GL)
endif()
target_compile_options(BossBattle PRIVATE -Wno-invalid-source-encoding -Wno-deprecated-declarations)
target_compile_definitions(BossBattle PRIVATE GL_SILENCE_DEPRECATION)
