#ifndef BLOCK_H
#define BLOCK_H

#include "footer.h"
#include <cstdint>
#include <string>
#include <vector>

namespace sst_log_parser {
namespace sst {

// compresstype + checksum
static const uint16_t kBlockTailSize = 1 + 4;

static const uint16_t kSeqSize = 7;
static const uint16_t kOpTypeSize = 1;
static const uint16_t kUserKeySuffixSize = kSeqSize + kOpTypeSize;

static const uint64_t kMaxSequenceNumber = ((0x1ull << 56) - 1);

struct InternalKey {
  std::string user_key;
  uint64_t sequence;
  uint8_t op_type;

  InternalKey() : sequence(kMaxSequenceNumber) {}
};

struct BlockEntry {
  uint64_t offset;
  uint32_t shared_size;
  uint32_t noshared_size;
  uint32_t value_size;
  InternalKey key;
  // std::variant<BlockHandle, std::string> value;
  BlockHandle handle;
  std::string value;

  BlockEntry() : shared_size(0), noshared_size(0), value_size(0) {}
};

class Block {
public:
  Block();
  virtual ~Block();

  virtual bool ParseKVs(const std::string &block_content,
                        const BlockHandle &handle, bool key_has_seqno,
                        bool is_index_block = false);
  virtual std::string ToString() const;
  std::vector<BlockEntry> GetBlockEntries();
  std::string GetOutputName(const std::string &block_name);

protected:
  std::vector<BlockEntry> entries_;

private:
  uint32_t num_restarts_;
  std::vector<uint32_t> restarts_;
  std::string last_full_key_;
};

} // namespace sst
} // namespace sst_log_parser
#endif