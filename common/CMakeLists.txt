cmake_minimum_required(VERSION 3.10)
project(common)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(${PROJECT_SOURCE_DIR}/include/)

add_definitions(-D_LINUX_)

add_library(common STATIC ${PROJECT_SOURCE_DIR}/src/arg_parser.cpp)

set_target_properties(common PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
)

set(COMMON_LIB ${CMAKE_BINARY_DIR}/lib/libcommon.a)
message("Value of MY_VARIABLE: ${COMMON_LIB}")

add_executable(arg_parser_demo ${PROJECT_SOURCE_DIR}/src/demo.cpp)
target_link_libraries(arg_parser_demo PRIVATE ${COMMON_LIB})

set_target_properties(arg_parser_demo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)