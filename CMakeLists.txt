cmake_minimum_required(VERSION 3.14)
project(FastServe VERSION 0.1.0 LANGUAGES CXX)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Source files
set(SOURCES
    src/main.cpp
    src/http/types.cpp
    src/http/parser.cpp
    src/handlers/file_handler.cpp
    src/server/connection.cpp
    src/server/server.cpp
)

# Main executable
add_executable(fastserve ${SOURCES})

# Include directories
target_include_directories(fastserve PRIVATE ${CMAKE_SOURCE_DIR}/src)

# Threading support
find_package(Threads REQUIRED)
target_link_libraries(fastserve PRIVATE Threads::Threads)

# Testing (optional, uncomment when ready)
# enable_testing()
# add_subdirectory(tests)

# Installation
install(TARGETS fastserve DESTINATION bin)
