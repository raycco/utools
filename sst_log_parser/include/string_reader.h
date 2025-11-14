#ifndef STRING_READER_H
#define STRING_READER_H
#include "coding.h"
#include <iostream>
#include <string>

namespace sst_log_parser {

template <typename T> T ReadFixed(std::string &input) {
  T value = DecodeFixed<T>(input.data());
  input = input.erase(0, sizeof(T));
  return value;
}

template <typename T> bool ReadVarint(std::string &input, T &value) {
  size_t byte_used = 0;
  bool success = DecodeVarint(input.data(), input.size(), value, byte_used);
  if (!success) {
    std::cout << "decode varint fail!" << std::endl;
    return false;
  }
  input.erase(0, byte_used);
  return true;
}

template <typename T>
bool ReadVarintEx(std::string &input, T &value, size_t &byte_used) {
  bool success = DecodeVarint(input.data(), input.size(), value, byte_used);
  if (!success) {
    std::cout << "decode varint fail!" << std::endl;
    return false;
  }
  input.erase(0, byte_used);
  return true;
}

void ReadString(std::string &input, size_t size, std::string &value);

} // namespace sst_log_parser

#endif