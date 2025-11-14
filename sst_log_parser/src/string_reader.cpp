#include "string_reader.h"

namespace sst_log_parser {

void ReadString(std::string &input, size_t size, std::string &value) {
  if (size > input.size()) {
    size = input.size();
  }
  value = input.substr(0, size);
  input.erase(0, size);
}
} // namespace sst_log_parser