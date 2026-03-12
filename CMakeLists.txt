cmake_minimum_required(VERSION 3.16)
project(CVCharacter VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(OpenCV REQUIRED)
find_package(glfw3  REQUIRED)

set(SOURCES
    src/main.cpp
    src/glad.c
    src/shader.cpp
    src/snake.cpp
    src/cv_processor.cpp
)

add_executable(CVCharacter ${SOURCES})

target_include_directories(CVCharacter PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(CVCharacter PRIVATE
    ${OpenCV_LIBS}
    glfw
    opengl32
)

add_custom_command(TARGET CVCharacter POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:CVCharacter>/shaders
    COMMENT "Copying shaders..."
)