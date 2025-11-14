#ifndef CODING_H
#define CODING_H

#include <cstddef>
#include <cstdint>
#include <stdint.h>
#include <string.h>
#include <string>

namespace sst_log_parser {

// The maximum length of a varint in bytes for 64-bit.
const uint8_t kMaxVarint64Length = 10;

template <typename T> inline std::string EncodeVarint(T value) {
  static_assert(std::is_unsigned<T>::value, "Encode Varint requires unsigned integer type");
  std::string result;

  do {
    uint8_t byte = value & 0x7F; // 取低7位
    value >>= 7;                 // 右移7位

    if (value != 0) {
      byte |= 0x80; // 设置最高位，表示还有后续字节
    }

    result.push_back(byte);
  } while (value != 0);

  return result;
}

template <typename T>
inline bool DecodeVarint(const char *data, size_t length, T &value,
                         size_t &bytes_used) {
  static_assert(std::is_unsigned<T>::value, "DecodeVarint requires unsigned integer type");
  value = 0;
  bytes_used = 0;

  if (data == nullptr || length == 0) {
    return false;
  }

  int shift = 0;
  constexpr int max_bits = sizeof(T) * 8;
  for (size_t i = 0; i < length; ++i) {
    if (shift >= max_bits) {
      return false; // 溢出保护：最多需要 max_bits 位
    }

    uint8_t byte = data[i];
    value |= static_cast<T>(byte & 0x7F) << shift;
    bytes_used++;

    // 检查最高位是否为0（表示结束）
    if ((byte & 0x80) == 0) {
      return true;
    }

    shift += 7;
  }

  return false; // 数据不完整
}

template <typename T> inline T DecodeFixed(const char *ptr) {
  T result;
  memcpy(&result, ptr, sizeof(result));
  return result;
}

} // namespace sst_log_parser
#endif