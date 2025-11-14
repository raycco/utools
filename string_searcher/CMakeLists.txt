cmake_minimum_required(VERSION 3.10)
project(file_str_searcher)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SRC_FILE 
    ${PROJECT_SOURCE_DIR}/src/main.cpp
    ${PROJECT_SOURCE_DIR}/src/string_searcher.cpp
    ${PROJECT_SOURCE_DIR}/src/stream_file_reader.cpp
    ${PROJECT_SOURCE_DIR}/src/stream_file_searcher.cpp
    ${PROJECT_SOURCE_DIR}/src/utils.cpp
)

include_directories(${PROJECT_SOURCE_DIR}/include/ ${PROJECT_SOURCE_DIR}/../common/include/)

add_definitions(-D_LINUX_)

add_executable(string_searcher ${SRC_FILE})
target_link_libraries(string_searcher stdc++fs pthread)

set_target_properties(string_searcher PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)