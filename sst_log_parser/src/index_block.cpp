#include "index_block.h"
#include "common.h"
#include <sstream>

namespace sst_log_parser {
namespace sst {
std::string IndexBlock::ToString() const {
  std::stringstream ss;
  for (auto &entry : entries_) {
    ss << "  Escape Key: " << UrlEscape(entry.key.user_key) << std::endl;
    ss << "  HEX Key: " << ToHexString(entry.key.user_key) << std::endl;
    ss << "  Block: offset = " << entry.handle.offset
       << ", size = " << std::dec << entry.handle.size << std::endl;
    ss << "  ----------" << std::endl;
  }

  return ss.str();
}

void IndexBlock::ClearBlockEntries() { entries_.clear(); }

} // namespace sst
} // namespace sst_log_parser