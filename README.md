### 介绍
1. sst_log_parser：解析rocksdb sst及log文件工具。
2. string_searcher：裸盘字符串检索工具。
### 编译
1. 获取代码。
```
$ git clone git@github.com:raycco/utools.git
```
2. 编译
```
$ mkdir build
$ cd build
$ cmake .. -DCMAKE_EXPORT_COMPILE_COMMANDS=1 -DCMAKE_BUILD_TYPE=Release
$ make
```
### RocksDB SST Format
![RocksDB SST](docs/rocksdb_sst_format.png)


