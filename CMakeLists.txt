cmake_minimum_required(VERSION 3.16)
project(zpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Z++ runtime library
add_library(zpp_runtime STATIC
    src/lexer.cpp
    src/parser.cpp
    src/memory_arena.cpp
    src/event_system.cpp
    src/physics.cpp
    src/interpreter.cpp
)
target_include_directories(zpp_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Z++ executable
add_executable(zpp src/main.cpp)
target_link_libraries(zpp PRIVATE zpp_runtime)

# Copy sample .zpp file to build directory
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/sample.zpp
               ${CMAKE_CURRENT_BINARY_DIR}/sample.zpp COPYONLY)
