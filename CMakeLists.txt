cmake_minimum_required(VERSION 3.10)
project(utools)

set(CMAKE_CXX_FLAGS "-fPIC")

add_subdirectory(common)
add_subdirectory(sst_log_parser)
add_subdirectory(string_searcher)
#add_subdirectory(rocksdb_demo)
