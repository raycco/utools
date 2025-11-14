cmake_minimum_required(VERSION 3.10)
project(sst_log_parser)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SRC_FILE 
    ${PROJECT_SOURCE_DIR}/src/main.cpp
    ${PROJECT_SOURCE_DIR}/src/parser.cpp
    ${PROJECT_SOURCE_DIR}/src/sst_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/log_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/wal_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/manifest_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/footer.cpp
    ${PROJECT_SOURCE_DIR}/src/block.cpp
    ${PROJECT_SOURCE_DIR}/src/index_block.cpp
    ${PROJECT_SOURCE_DIR}/src/meta_blocks.cpp
    ${PROJECT_SOURCE_DIR}/src/data_block.cpp
    ${PROJECT_SOURCE_DIR}/src/common.cpp
    ${PROJECT_SOURCE_DIR}/src/command_line.cpp
    ${PROJECT_SOURCE_DIR}/src/string_reader.cpp
    ${PROJECT_SOURCE_DIR}/src/crc32.cpp
    ${PROJECT_SOURCE_DIR}/src/file_manager.cpp
)

include_directories(${PROJECT_SOURCE_DIR}/include/)

add_definitions(-D_LINUX_)

add_executable(sst_log_parser ${SRC_FILE})
target_link_libraries(sst_log_parser stdc++fs)

set_target_properties(sst_log_parser PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)