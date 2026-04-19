cmake_minimum_required(VERSION 3.29)

project(base64 C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(
	base64
	src/base64.c
	src/allocator.c
)

target_link_options(
	base64
	PRIVATE
	-Wl,--allow-undefined,--no-entry
	-nostdlib
)

target_compile_options(
	base64
	PRIVATE
	-nostdlib
	-O3
	-msimd128
	-mbulk-memory
)

target_include_directories(
	base64
	PRIVATE
	include
)

set_target_properties(base64 PROPERTIES SUFFIX ".wasm")
