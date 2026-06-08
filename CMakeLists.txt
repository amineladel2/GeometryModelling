cmake_minimum_required(VERSION 3.10)
project(TP)
set(CMAKE_CXX_STANDARD 17)

find_package(OpenGL REQUIRED)
find_package(glm REQUIRED)

find_path(GLEW_INCLUDE_DIR GL/glew.h
    PATHS /opt/homebrew/include /usr/local/include)
find_library(GLEW_LIBRARY NAMES GLEW glew
    PATHS /opt/homebrew/lib /usr/local/lib)

include_directories(
    ${GLEW_INCLUDE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

set(SOURCE_FILES
    src/main.cpp
    src/point3d.cpp
    src/vector3d.cpp
    src/halfedge.cpp
    src/vertex.cpp
    src/face.cpp
    src/mesh.cpp
    src/geometrytests.cpp
)

add_executable(${PROJECT_NAME} ${SOURCE_FILES})

target_link_libraries(${PROJECT_NAME}
    ${OPENGL_LIBRARIES}
    ${GLEW_LIBRARY}
    "-framework GLUT"
    glm::glm
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/assets/meshes/cgear.obj
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/cgear.obj
)
