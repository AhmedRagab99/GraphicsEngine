cmake_minimum_required(VERSION 3.24)

project(GraphicsEngine CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Debug by default: NDebug statys undifinded so the validation layer are on
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Debug)
endif()

# Apple frameworks and the Metal shader toolchain (xcrun metal / metallib, from Xcode's command-line tools).
find_library(METAL_FRAMEWORK Metal REQUIRED)
find_library(METALFX_FRAMEWORK MetalFX REQUIRED)
find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)
find_library(QUARTZCORE_FRAMEWORK QuartzCore REQUIRED)
find_program(XCRUN xcrun REQUIRED)

# find the library for vulkan
find_package(Vulkan REQUIRED)

# COMPILER FLAGS FOR THE METAL SHADER COMPILER AND METALLIB TOOLCHAIN
set(SHADER_SRC ${CMAKE_SOURCE_DIR}/shaders/*.metal)
set(METALLIB_OUTPUT_DIR ${CMAKE_BINARY_DIR}/shaders.metallib)

# add custom command to compile metal shaders into a metallib file
add_custom_command(
	OUTPUT ${METALLIB_OUTPUT_DIR}
	COMMAND ${XCRUN} -sdk macosx metal -std=metal4.0 -c ${SHADER_SRC} -o ${CMAKE_BINARY_DIR}/shaders.air
	COMMAND ${XCRUN} -sdk macosx metallib ${CMAKE_BINARY_DIR}/shaders.air -o ${METALLIB_OUTPUT_DIR}
	DEPENDS ${SHADER_SRC}
	COMMENT "Compiling Metal shaders into a metallib file"
)

# this one is used to make sure the shaders are built before the main target

# meshoptimizer: meshlet building and mesh optimisation
add_subdirectory(external/meshoptimizer)
add_subdirectory(external/SDL3)

# glm: CPU-side maths (header-only, glm::glm).
add_subdirectory(external/glm)
add_subdirectory(external/glfw)

# Dear ImGui core + SDL3 platform backend, without a renderer backend: the framework brings its own Metal 4 renderer
# (common/src/imgui_impl_metal4.cpp), because the upstream Metal backend only speaks the Metal 3 encoder API.
add_library(imgui_core STATIC
	external/imgui/imgui.cpp
	external/imgui/imgui_draw.cpp
	external/imgui/imgui_tables.cpp
	external/imgui/imgui_widgets.cpp
	external/imgui/imgui_demo.cpp
	external/imgui/backends/imgui_impl_sdl3.cpp)
target_include_directories(imgui_core PUBLIC external/imgui external/imgui/backends)
target_link_libraries(imgui_core PUBLIC SDL3::SDL3)

# now the executable target for the graphics engine itself, which links to the Metal framework and the compiled shaders
add_executable(GraphicsEngine src/main.cpp src/Renderer.cpp)
target_include_directories(GraphicsEngine PRIVATE external/Metal-cpp)
target_link_libraries(GraphicsEngine PRIVATE SDL3::SDL3
	${METAL_FRAMEWORK}
	${METALFX_FRAMEWORK}
	${FOUNDATION_FRAMEWORK}
	${QUARTZCORE_FRAMEWORK}
	imgui_core
	meshoptimizer
	Vulkan::Vulkan
	glfw
	glm
)

# adding the glsl library to spir-v
find_program(GLSLC glslc HINTS $ENV{VULKAN_SDK}/bin REQUIRED)
set(SHADER_SOURCES shaders/shader.vert shaders/shader.frag)

foreach(SRC ${SHADER_SOURCES})
	get_filename_component(NAME ${SRC} NAME)
	set(SPV ${CMAKE_BINARY_DIR}/shaders/${NAME}.spv)
	add_custom_command(
		OUTPUT ${SPV}
		COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/shaders

		# that next command will translate the glsl code to spir-v
		COMMAND ${GLSLC} ${CMAKE_SOURCE_DIR}/${SRC} -o ${SPV}
		DEPENDS ${CMAKE_SOURCE_DIR}/${SRC}
		COMMENT "Compiling ${SRC}")
	list(APPEND SPV_FILES ${SPV})
endforeach()

add_custom_target(shaders ALL DEPENDS ${METALLIB_OUTPUT_DIR} ${SPV_FILES})
add_dependencies(GraphicsEngine shaders)

# `cmake --build build --target run` rebuilds GraphicsEngine if needed, then runs it
add_custom_target(run COMMAND GraphicsEngine DEPENDS GraphicsEngine USES_TERMINAL)
