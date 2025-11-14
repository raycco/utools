#ifndef UTILS_H
#define UTILS_H
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <ios>
#include <sstream>
#include <string>

namespace string_searcher {
/*
 * return x rounded up to an align boundary
 * eg, p2roundup(0x1234, 0x100) == 0x1300 (0x13*align)
 * eg, p2roundup(0x5600, 0x100) == 0x5600 (0x56*align)
 */
template <typename T> 
constexpr inline T p2roundup(T x, T align) {
  return -(-x & -align);
}

/*
 * return x rounded down to an align boundary
 * eg, p2align(1200, 1024) == 1024 (1*align)
 * eg, p2align(1024, 1024) == 1024 (1*align)
 * eg, p2align(0x1234, 0x100) == 0x1200 (0x12*align)
 * eg, p2align(0x5600, 0x100) == 0x5600 (0x56*align)
 */
template <typename T> 
constexpr inline T p2align(T x, T align) {
  return x & -align;
}

inline bool ishexstring(const std::string &str) {
  for (char c : str) {
    if (!std::isxdigit(c)) {
      return false;
    }
  }
  return true;
}

inline std::string hex2string(const std::string &hex) {
  std::string result;
  if (hex.length() % 2 != 0) {
    throw std::invalid_argument("hexadecimal strings must have even lengths");
  }

  for (size_t i = 0; i < hex.length(); i += 2) {
    std::string byte_string = hex.substr(i, 2);
    char byte = (char)strtol(byte_string.c_str(), nullptr, 16);
    result.push_back(byte);
  }
  return result;
}

inline std::string string2hex(const std::string &input) {
  std::stringstream ss;
  for (unsigned char c : input) {
      ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
  }
  return ss.str();
}

// 大小解析工具函数
size_t parse_size(const std::string &size_str);

// 格式化大小显示
std::string format_size(uintmax_t size);

// 解析偏移量（支持十六进制和十进制）
size_t parse_offset(const std::string& offset_str);

} // namespace string_searcher
#endif