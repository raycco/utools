#ifndef FOOTER_H
#define FOOTER_H

#include "coding.h"
#include <cstdint>

namespace sst_log_parser {
namespace sst {

static const uint64_t kBlockBasedTableMagicNumber = 0x88e241b785f4cff7ull;
static const uint64_t kLegacyBlockBasedTableMagicNumber = 0xdb4775248b80fb57ull;
static const uint16_t kMagicNumberSize = 8;

static const uint16_t kBlockHandleMaxLength = kMaxVarint64Length + kMaxVarint64Length;
static const uint16_t kFooterMinLength = 2 * kBlockHandleMaxLength + 8;
static const uint16_t kFooterMaxLength = 1 + 2 * kBlockHandleMaxLength + 4 + 8;

struct BlockHandle {
  uint64_t offset;
  uint64_t size;

  BlockHandle() : offset(0), size(0) {}
};

struct Footer {
  uint8_t checksum_type;
  BlockHandle metaindex_handle;
  BlockHandle index_handle;
  uint32_t version;
  uint64_t magic_number;

  Footer() : magic_number(0) {}

  bool Parse(const std::string &footer_content);
  bool ParseBlockHandle(std::string &input, BlockHandle &handle);
};

} // namespace sst
} // namespace sst_log_parser

#endif