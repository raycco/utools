#include "utils.h"

namespace string_searcher {
size_t parse_size(const std::string &size_str) {
  if (size_str.empty()) {
    throw std::invalid_argument("size string is empty");
  }

  char unit = std::tolower(size_str.back());
  std::string number_str = size_str;

  if (std::isalpha(unit)) {
    number_str = size_str.substr(0, size_str.length() - 1);
  } else {
    unit = 'b';
  }

  size_t multiplier = 1;
  switch (unit) {
  case 'k':
    multiplier = 1024;
    break;
  case 'm':
    multiplier = 1024 * 1024;
    break;
  case 'g':
    multiplier = 1024 * 1024 * 1024;
    break;
  case 'b':
    multiplier = 1;
    break;
  default:
    throw std::invalid_argument("unknown unit: " + std::string(1, unit));
  }

  try {
    return std::stoul(number_str) * multiplier;
  } catch (const std::exception &) {
    throw std::invalid_argument("无效的数字: " + number_str);
  }
}

std::string format_size(uintmax_t size) {
  const char *units[] = {"B", "KB", "MB", "GB", "TB"};
  int unit_index = 0;
  double formatted_size = static_cast<double>(size);

  while (formatted_size >= 1024.0 && unit_index < 4) {
    formatted_size /= 1024.0;
    unit_index++;
  }

  std::ostringstream oss;
  oss << std::fixed << std::setprecision(2) << formatted_size << " "
      << units[unit_index];
  if (size > 0) {
    oss << " (" << size << " bytes)";
  }
  return oss.str();
}

size_t parse_offset(const std::string& offset_str) {
    if (offset_str.empty()) {
        throw std::invalid_argument("offset str is empty");
    }
    
    try {
        if (offset_str.length() > 2 && offset_str.substr(0, 2) == "0x") {
            // 十六进制
            return std::stoul(offset_str.substr(2), nullptr, 16);
        } else {
            // 十进制
            return std::stoul(offset_str);
        }
    } catch (const std::exception&) {
        throw std::invalid_argument("unavailable offset str: " + offset_str);
    }
}

} // namespace string_searcher