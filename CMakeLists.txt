cmake_minimum_required(VERSION 3.23)
project(hello_world_presents_glfw_opengl_cube)

set(CMAKE_C_STANDARD 11)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

find_package(glfw3 REQUIRED)

include(FetchContent)

FetchContent_Declare(
    cglm
    GIT_REPOSITORY https://github.com/recp/cglm.git
)

FetchContent_MakeAvailable(cglm)

add_executable(hello_world_presents_glfw_opengl_cube src/main.c src/gl.c)
target_include_directories(hello_world_presents_glfw_opengl_cube PRIVATE include)
target_link_libraries(hello_world_presents_glfw_opengl_cube PRIVATE glfw cglm m)

add_custom_command(
    TARGET hello_world_presents_glfw_opengl_cube # The name of your executable or library target
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/" # Source directory
            "$<TARGET_FILE_DIR:hello_world_presents_glfw_opengl_cube>/assets/" # Destination next to app binary
    COMMENT "Copying asset files"
)