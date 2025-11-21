#include "meta_blocks.h"
#include "common.h"
#include "string_reader.h"
#include <sstream>

namespace sst_log_parser {
namespace sst {

void PropertiesBlock::ParseProperties(const std::string &block_content,
                                      const BlockHandle &handle) {
  ParseKVs(block_content, handle, false);
  for (auto entry : entries_) {
    std::string &key = entry.key.user_key;
    if (PropertiesNamesUint64.count(key)) {
      ReadVarint<uint64_t>(entry.value, uint64_properties_[key]);
    } else if (PropertiesNamesStr.count(key)) {
      str_properties_[key] = entry.value;
    } else {
      if (kIndexType == key) {
        uint64_properties_[key] = ReadFixed<uint32_t>(entry.value);
      } else {
        user_collected_properties_[key] = entry.value;
      }
    }
  }
}

bool PropertiesBlock::GetIndexType(uint64_t &index_type) {
  if (uint64_properties_.count(kIndexType)) {
    index_type = uint64_properties_[kIndexType];
    return true;
  }
  return false;
}

std::string PropertiesBlock::ToString() const {
  std::stringstream ss;
  for (auto &property : uint64_properties_) {
    ss << "  " << property.first << ": " << property.second << std::endl;
  }
  for (auto &property : str_properties_) {
    ss << "  " << property.first << ": " << property.second << std::endl;
  }

  for (auto &property : user_collected_properties_) {
    ss << "  " << property.first << ": " << property.second << std::endl;
  }
  return ss.str();
}

std::string RangeDelBlock::ToString() const {
  std::stringstream ss;
  for (auto &entry : entries_) {
    ss << "  Offset: " << entry.offset << std::hex 
       << "(0x" << entry.offset << ")" << std::dec << std::endl;
    ss << "  Escape Begin Key: " << UrlEscape(entry.key.user_key) << std::endl;
    // ss << "  HEX Key: " << ToHexString(entry.user_key) << std::endl;
    ss << "  Escape End Key: " << UrlEscape(entry.value) << std::endl;
    ss << "  ---------" << std::endl;
  }
  return ss.str();
}

std::string CompressionDictBlock::ToString() const {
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

void FilterBlock::ParseFilter(const std::string &block_content,
                              const BlockHandle &handle, uint64_t index_type) {
  if (index_type == kTwoLevelIndexSearch) {
    ParseKVs(block_content, handle, true, true);
  } else {
    // todo
  }
}

std::string FilterBlock::ToString() const {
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

} // namespace sst
} // namespace sst_log_parser