cmake_minimum_required(VERSION 3.11.0)
project(strings2 VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)

include_directories (${strings2_SOURCE_DIR}/strings)

file (GLOB strings2_SOURCES
    ${strings2_SOURCE_DIR}/strings/*.cpp
)

add_executable (strings2 ${strings2_SOURCES})
