cmake_minimum_required(VERSION 3.10)
project(rocksdb_demo)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "-fPIC")

set(SRC_FILE 
    ${PROJECT_SOURCE_DIR}/src/main.cpp 
    ${PROJECT_SOURCE_DIR}/src/rocksdb_wrapper.cpp
)
set(ROCKSDB_LIB ${PROJECT_SOURCE_DIR}/lib/librocksdb.so)

include_directories(${PROJECT_SOURCE_DIR}/include/)

add_definitions(-D_LINUX_)

add_executable(rocksdb_demo ${SRC_FILE})
target_link_libraries(rocksdb_demo ${ROCKSDB_LIB} pthread)

set_target_properties(rocksdb_demo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)