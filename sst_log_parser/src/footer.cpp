#include "footer.h"
#include "string_reader.h"
#include <cstdint>
#include <iostream>

namespace sst_log_parser {
namespace sst {

bool Footer::ParseBlockHandle(std::string &input, BlockHandle &handle) {
  uint64_t offset, size;
  if (!ReadVarint<uint64_t>(input, offset)) {
    return false;
  }
  if (!ReadVarint<uint64_t>(input, size)) {
    return false;
  }

  handle.offset = offset;
  handle.size = size;
  return true;
}

bool Footer::Parse(const std::string &footer_content) {

  // 跳到文件末尾读取 footer
  std::string footer_content_cp = footer_content;
  size_t footer_size = footer_content_cp.size();

  // 读取 magic number
  std::string str_magic =
      footer_content_cp.substr(footer_size - kMagicNumberSize);
  magic_number = ReadFixed<uint64_t>(str_magic);

  if (magic_number == kBlockBasedTableMagicNumber) {
    std::string str_version =
        footer_content_cp.substr(footer_size - kMagicNumberSize - 4, 4);
    // 读取 version
    version = ReadFixed<uint32_t>(str_version);

    // 读取checksum type
    checksum_type = ReadFixed<uint8_t>(footer_content_cp);

    // 读取 metaindex block handle
    ParseBlockHandle(footer_content_cp, metaindex_handle);

    // 读取 index block handle
    ParseBlockHandle(footer_content_cp, index_handle);

  } else if (magic_number == kLegacyBlockBasedTableMagicNumber) {
    // 读取 metaindex block handle
    ParseBlockHandle(footer_content_cp, metaindex_handle);

    // 读取 index block handle
    ParseBlockHandle(footer_content_cp, index_handle);

  } else {
    std::cerr << "Invalid magic number: 0x" << std::hex << magic_number
              << ", expected: 0x" << kBlockBasedTableMagicNumber << " or 0x"
              << kLegacyBlockBasedTableMagicNumber << std::dec << std::endl;
    return false;
  }

  return true;
}
} // namespace sst
} // namespace sst_log_parser