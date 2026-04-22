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
    ${CMAKE_SOURCE_DIR}/Include
)

set(SOURCE_FILES
    src/Main.cpp
    src/Point3D.cpp
    src/Vector3D.cpp
    src/HalfEdge.cpp
    src/Vertex.cpp
    src/Face.cpp
    src/Mesh.cpp
    src/GeometryTests.cpp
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
        ${CMAKE_SOURCE_DIR}/Shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/Shaders
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/assets/meshes/cgear.obj
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/cgear.obj
)
