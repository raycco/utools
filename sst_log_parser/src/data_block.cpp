#include "data_block.h"
#include "common.h"
#include <sstream>

namespace sst_log_parser {
namespace sst {

std::string DataBlock::ToString() const {
  std::stringstream ss;
  for (auto &entry : entries_) {
    ss << "  Offset: " << entry.offset << std::hex 
       << "(0x" << entry.offset << ")" << std::dec << std::endl;
    ss << "  Escape Key: " << UrlEscape(entry.key.user_key) << std::endl;
    // ss << "  HEX Key: " << ToHexString(entry.user_key) << std::endl;
    // if(std::holds_alternative<std::string>(entry.value))
    ss << "  HEX Value: " << ToHexString(entry.value) << std::endl;
    ss << "  -----------" << std::endl;
  }

  return ss.str();
}

void DataBlock::ClearBlockEntries() { entries_.clear(); }

} // namespace sst
} // namespace sst_log_parser