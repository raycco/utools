#include "rocksdb/write_batch.h"
#include "rocksdb_wrapper.h"
#include <cstdio>
#include <iostream>

int main() {
  std::cout << "rocksdb demo" << std::endl;
  RocksDBWrapper db;

  // 打开数据库
  if (!db.Open("./my_rocksdb_test")) {
    return -1;
  }

  std::string base_str =
      "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789==";
  std::string value_5k;
  for (int i = 0; i < 40; i++) {
    value_5k += base_str;
  }

  // 写入数据
  if (db.Put("A_value_5k", value_5k)) {
    std::cout << "Successfully put value_5k" << std::endl;
  }

  // 写入数据
  if (db.Put("key1", "value1")) {
    std::cout << "Successfully put key1" << std::endl;
  }

  // 读取数据
  std::string value;
  if (db.Get("key1", value)) {
    std::cout << "key1 = " << value << std::endl;
  }

  // 删除数据
  if (db.Delete("key1")) {
    std::cout << "Successfully deleted key1" << std::endl;
  }

  // 写入数据
  if (db.Put("key2", "value2")) {
    std::cout << "Successfully put key2" << std::endl;
  }

  // Batch
  int count = 0;
  std::unordered_map<std::string, std::string> kvs;
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      std::string key = "Key" + std::to_string(count);
      std::string value = "Value" + std::to_string(count);
      kvs[key] = value;
      count++;
    }
    if (db.PutBatch(kvs).success) {
      std::cout << "Successfully WriteBatch 1" << std::endl;
    }
  }

  // DeleteRange
  if (db.DeleteRange("Key10", "Key20")) {
    std::cout << "Successfully DeleteRange" << std::endl;
  }

  kvs.clear();
  for (int i = 100; i < 120; i++) {
    for (int j = 0; j < 10; j++) {
      std::string key = "Key_batch" + std::to_string((i + 1) * j);
      std::string value = "Value_batch" + std::to_string((i + 1) * j);
      kvs[key] = value;
    }
    if (db.PutBatch(kvs).success) {
      std::cout << "Successfully WriteBatch 2" << std::endl;
    }
  }

  kvs.clear();
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      std::string key = "ace_value_5k_" + std::to_string((i + 1) * j);
      std::string value = value_5k + "_" + std::to_string((i + 1) * j);
      kvs[key] = value;
    }
    if (db.PutBatch(kvs).success) {
      std::cout << "Successfully WriteBatch 3" << std::endl;
    }
  }
  

  kvs.clear();
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      std::string key = "gik_value_5k_" + std::to_string((i + 1) * j);
      std::string value = value_5k + "_" + std::to_string((i + 1) * j);
      kvs[key] = value;
    }
    if (db.PutBatch(kvs).success) {
      std::cout << "Successfully WriteBatch 4" << std::endl;
    }
  }
  

  kvs.clear();
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      std::string key = "opq_value_5k_" + std::to_string((i + 1) * j);
      std::string value = value_5k + "_" + std::to_string((i + 1) * j);
      kvs[key] = value;
    }
  }
  if (db.PutBatch(kvs).success) {
    std::cout << "Successfully WriteBatch 5" << std::endl;
  }

  std::vector<std::string> keys;
  for (int j = 0; j < 10; j++) {
    std::string key = "Key" + std::to_string(j + 20);
    keys.push_back(key);
  }

  if (db.DeleteBatch(keys).success) {
    std::cout << "Successfully DeleteBatch" << std::endl;
  }

  if (db.Put("key2000", "value2000")) {
    std::cout << "Successfully WriteBatch 6" << std::endl;
  }

  if (db.DeleteRange("Key50", "Key60")) {
    std::cout << "Successfully DeleteRange" << std::endl;
  }

  // 迭代数据
  db.Iterate([](const std::string &key, const std::string &value) {
    std::cout << key << " => " << value << std::endl;
    return true; // 继续迭代
  });

  // 前缀搜索
  db.IteratePrefix("key", [](const std::string &key, const std::string &value) {
    std::cout << "Prefix match: " << key << " => " << value << std::endl;
    return true;
  });

  getchar();

  return 0;
}