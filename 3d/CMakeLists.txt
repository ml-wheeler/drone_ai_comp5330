cmake_minimum_required(VERSION 3.20)
project(Drone3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)

add_subdirectory(glfw)
add_subdirectory(glm)

add_library(glad STATIC glad/src/glad.c)
target_include_directories(glad PUBLIC glad/include)

find_package(OpenGL REQUIRED)

add_executable(Drone3D
    main.cpp
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/backends/imgui_impl_glfw.cpp
    imgui/backends/imgui_impl_opengl3.cpp
)

target_include_directories(Drone3D PRIVATE imgui)

target_link_libraries(Drone3D PRIVATE glad glfw glm OpenGL::GL)

add_custom_target(run 
    COMMAND $<TARGET_FILE:Drone3D>
    DEPENDS Drone3D
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL
    )