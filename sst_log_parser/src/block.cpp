#include "block.h"
#include "string_reader.h"
#include <iostream>

namespace sst_log_parser {
namespace sst {

Block::Block() {}

Block::~Block() {
  if (!entries_.empty()) {
    entries_.clear();
  }
}

bool Block::ParseKVs(const std::string &block_content,
                     const BlockHandle &handle, bool key_has_seqno,
                     bool is_index_block) {
  size_t size = block_content.size();
  std::string str_num_restarts = block_content.substr(size - 4, 4);
  num_restarts_ = ReadFixed<uint32_t>(str_num_restarts);

  std::string str_restarts = block_content.substr(size - 4 - num_restarts_ * 4);
  restarts_.resize(num_restarts_);
  for (int i = 0; i < num_restarts_; i++) {
    restarts_[i] = ReadFixed<uint32_t>(str_restarts);
  }

  uint64_t entry_offset = handle.offset;
  std::string str_kv = block_content.substr(0, size - 4 - num_restarts_ * 4);
  while (!str_kv.empty()) {
    BlockEntry entry;
    size_t shared_size_byte_used = 0, noshared_size_byte_used = 0,
           value_size_byte_used = 0;
    if (!ReadVarintEx<uint32_t>(str_kv, entry.shared_size, shared_size_byte_used) ||
        !ReadVarintEx<uint32_t>(str_kv, entry.noshared_size, noshared_size_byte_used) ||
        !ReadVarintEx<uint32_t>(str_kv, entry.value_size, value_size_byte_used)) {
      std::cerr << "[Block::ParseKV]parse shared_size, noshared_size or value_size error"
                << std::endl;
      return false;
    }

    uint32_t user_key_size;
    if (!key_has_seqno) {
      user_key_size = entry.noshared_size;
    } else {
      user_key_size = entry.noshared_size - kUserKeySuffixSize;
    }
    if (user_key_size < 0) {
      std::cerr << "[Block::ParseKV]user_key_size(" << user_key_size << ") <= 0" << std::endl;
      return false;
    }
    ReadString(str_kv, user_key_size, entry.key.user_key);
    if (entry.shared_size != 0) {
      entry.key.user_key = last_full_key_.substr(0, entry.shared_size) + entry.key.user_key;
    }
    last_full_key_ = entry.key.user_key;

    if (key_has_seqno) {
      uint64_t seq_and_type = ReadFixed<uint64_t>(str_kv);
      entry.key.op_type = seq_and_type & 0xFF;
      entry.key.sequence = seq_and_type >> 8;
    }

    if (is_index_block) {
      ReadVarint<uint64_t>(str_kv, entry.handle.offset);
      ReadVarint<uint64_t>(str_kv, entry.handle.size);
    } else {
      ReadString(str_kv, entry.value_size, entry.value);
    }

    entry.offset = entry_offset;
    entries_.push_back(entry);
    entry_offset = entry_offset + shared_size_byte_used +
                   noshared_size_byte_used + value_size_byte_used +
                   entry.noshared_size + entry.value_size;
  }
  return true;
}

std::vector<BlockEntry> Block::GetBlockEntries() { return entries_; }

std::string Block::ToString() const { return ""; }

} // namespace sst
} // namespace sst_log_parser