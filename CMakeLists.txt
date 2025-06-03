cmake_minimum_required(VERSION 3.10)

project(pogl VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_BUILD_TYPE Debug)

set(CMAKE_MODULE_PATH "${POGL_SOURCE_DIR}/cmake")

set(FullOutputDir "${CMAKE_SOURCE_DIR}/build/${CMAKE_SYSTEM_NAME}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${FullOutputDir}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${FullOutputDir}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${FullOutputDir}")

add_compile_options(-Wall -Wextra -std=c++20)

find_package(OpenGL REQUIRED)
include_directories(${OPENGL_INCLUDE_DIRS})

# Avoid building the tests, examples and docs
set(GLFW_BUILD_WAYLAND
    ON
    CACHE BOOL "" FORCE)
set(GLFW_BUILD_X11
    OFF
    CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS
    OFF
    CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS
    OFF
    CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES
    OFF
    CACHE BOOL "" FORCE)

add_subdirectory(vendor/imgui)
add_subdirectory(vendor/glm)
add_subdirectory(vendor/glfw)
add_subdirectory(vendor/glad)
add_subdirectory(vendor/stb)

file(GLOB_RECURSE HEADERS "src/*.hh")
file(GLOB_RECURSE SOURCES "src/*.cc")
file(GLOB_RECURSE VERTEX "assets/*.vs")
file(GLOB_RECURSE FRAGMENTS "assets/*.fs")
file(GLOB_RECURSE IMAGES "assets/*.jpg")

add_executable(
  pogl
  ${SOURCES}
  ${HEADERS}
  ${VERTEX}
  ${FRAGMENTS}
  ${IMAGES}
  vendor/ImGuiFileDialog/ImGuiFileDialog.cpp
  vendor/ImGuizmo/ImGuizmo.h
  vendor/ImGuizmo/ImGuizmo.cpp)

target_include_directories(pogl PUBLIC "src" vendor/ImGuiFileDialog
                                       vendor/ImGuizmo)
add_compile_definitions(GLFW_INCLUDE_NONE)

target_link_libraries(pogl PUBLIC glfw glm::glm glad imgui stb)
