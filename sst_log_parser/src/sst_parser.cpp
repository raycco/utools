#include "sst_parser.h"
#include "crc32.h"
#include "meta_blocks.h"
#include "string_reader.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>

namespace sst_log_parser {
namespace sst {

SSTParser::SSTParser(const std::string &in_filename,
                     const std::string &out_filename, bool verify)
    : Parser(in_filename, out_filename, verify) {}

bool SSTParser::ParseFooter() {
  if (file_size_ < kFooterMinLength) {
    std::cout << "file too small: " << file_size_ << std::endl;
    return false;
  }

  std::string footer_content;
  if (file_size_ > kFooterMaxLength) {
    ReadFile(-kFooterMaxLength, kFooterMaxLength, footer_content, false);
  } else {
    ReadFile(-kFooterMinLength, kFooterMinLength, footer_content, false);
  }

  if (!footer_.Parse(footer_content)) {
    return false;
  }
  return true;
}

bool SSTParser::ParseBlock(const std::string &block_name,
                           const BlockHandle &handle, bool dump) {
  std::string block_content;
  ReadFile(handle.offset, handle.size + kBlockTailSize, block_content);
  if (verify_ && !VerifyBlock(block_name, block_content, handle) && !dump) {
    return false;
  } else {
    std::string str_compress_type = block_content.substr(handle.size, 1);
    CompressionType compress_type;
    compress_type = (CompressionType)ReadFixed<uint8_t>(str_compress_type);

    std::string uncompress_block_content;
    if (!UncompressBlock(block_content, compress_type,
                         uncompress_block_content)) {
      return false;
    }

    uncompress_block_content = uncompress_block_content.substr(0, handle.size);
    if (block_name == kTopIndexBlock) {
      index_block_.ParseKVs(uncompress_block_content, handle, true, true);
    } else if (block_name == kSecIndexBlock) {
      sub_index_block_.ParseKVs(uncompress_block_content, handle, true, true);
    } else if (block_name == kMetaIndexBlock) {
      metaindex_block_.ParseKVs(uncompress_block_content, handle, false, true);
    } else if (block_name == kPropertiesBlock) {
      properties_block_.ParseProperties(uncompress_block_content, handle);
    } else if (block_name == kRangeDelBlock) {
      range_del_block_.ParseKVs(uncompress_block_content, handle, true);
    } else if (block_name == kCompressionDictBlock) {
      // todo
    } else if (block_name.find(kFilterPrefix) != std::string::npos) { // todo
      uint64_t index_type;
      if (properties_block_.GetIndexType(index_type)) {
        filter_block_.ParseFilter(uncompress_block_content, handle, index_type);
      }
    } else if (block_name == kDataBlock) {
      data_block_.ParseKVs(uncompress_block_content, handle, true);
    } else {
      std::cerr << "unknown block: " << block_name << std::endl;
    }
  }
  return true;
}

bool SSTParser::ParseIndexBlocks() {
  if (!ParseBlock(kMetaIndexBlock, footer_.metaindex_handle)) {
    std::cerr << "parser meta index block fail" << std::endl;
    return false;
  }
  if (!ParseBlock(kTopIndexBlock, footer_.index_handle)) {
    std::cerr << "parser index block fail" << std::endl;
    return false;
  }
  return true;
}

bool SSTParser::ParseSubIndexBlocks() {
  uint64_t index_type;
  if (!properties_block_.GetIndexType(index_type)) {
    return false;
  }
  if (index_type > IndexType::kTwoLevelIndexSearch ||
      index_type < IndexType::kBinarySearch) {
    return false;
  }
  uint32_t counter = 0;
  if (index_type == IndexType::kTwoLevelIndexSearch) {
    for (auto &entry : index_block_.GetBlockEntries()) {
      if (!ParseBlock(kSecIndexBlock, entry.handle)) {
        std::cerr << "parser sub index block # " << counter + 1
                  << " @ offset = " << entry.handle.offset
                  << " size = " << entry.handle.size << " fail" << std::endl;
      } else {
        sub_index_blocks_.push_back(sub_index_block_);
        if (index_block_.GetBlockEntries().size() != sub_index_blocks_.size()) {
          sub_index_block_.ClearBlockEntries();
        }
      }
      counter++;
    }
  }
  return true;
}

bool SSTParser::ParseDataBlocks(bool dump) {
  uint32_t counter = 0;
  uint64_t index_type;
  if (!properties_block_.GetIndexType(index_type)) {
    return false;
  }
  std::vector<BlockEntry> entries;
  if (index_type == IndexType::kTwoLevelIndexSearch) {
    for (auto &index_block : sub_index_blocks_) {
      for (auto &entry : index_block.GetBlockEntries()) {
        entries.emplace_back(entry);
      }
    }
  } else {
    entries = index_block_.GetBlockEntries();
  }

  for (auto &entry : entries) {
    if (!ParseBlock(kDataBlock, entry.handle, dump)) {
      std::cerr << "parser data block # " << counter + 1
                << " @ offset = " << entry.handle.offset
                << " size = " << entry.handle.size << " fail" << std::endl;
    }
    if (dump) {
      DumpDataBlock(data_block_, entry.handle, counter);
    }
    data_block_.ClearBlockEntries();
    counter++;
  }

  std::cout << "total data blocks: " << counter << std::endl;

  return true;
}

bool SSTParser::ParseMetaBlocks() {
  // parse properties block first
  std::vector<BlockEntry> entries = metaindex_block_.GetBlockEntries();
  std::reverse(entries.begin(), entries.end());
  for (auto &entry : entries) {
    std::string block_name = entry.key.user_key;
    if (!ParseBlock(block_name, entry.handle)) {
      std::cerr << "parser " << GetOutputName(block_name) << " fail" << std::endl;
    }
  }
  return true;
}

bool SSTParser::VerifyBlock(const std::string &block_name,
                            const std::string &block_content,
                            const BlockHandle &handle) {
  std::string block_content_cp = block_content;
  std::string str_checksum = block_content_cp.substr(handle.size + 1);
  uint32_t stored_checksum = ReadFixed<uint32_t>(str_checksum);
  uint32_t unmask_stored_checksum;
  uint32_t actual_checksum = 0, mask_actual_checksum = 0;

  const char *data = block_content_cp.data();
  switch (footer_.checksum_type) {
  case kNoChecksum: {
    break;
  }
  case kCRC32c: {
    unmask_stored_checksum = crc32c::Unmask(stored_checksum);
    actual_checksum = crc32c::Value(data, handle.size + 1);
    mask_actual_checksum = crc32c::Mask(actual_checksum);
    break;
  }
  case kxxHash: { // todo
    break;
  }
  case kxxHash64: { // todo
    break;
  }
  default: {
    break;
  }
  }
  if (footer_.checksum_type != kNoChecksum &&
      actual_checksum != unmask_stored_checksum) {
    std::cerr << GetOutputName(block_name) << " checksum mismatch: expected "
              << actual_checksum << "(store: " << mask_actual_checksum
              << "), got " << unmask_stored_checksum
              << "(store: " << stored_checksum
              << "), offset = " << handle.offset << " size = " << handle.size
              << std::endl;
    return false;
  }
  return true;
}

bool SSTParser::UncompressBlock(const std::string &compress_block_content,
                                CompressionType compress_type,
                                std::string &uncompress_block_content) {
  uncompress_block_content = compress_block_content;
  if (compress_type != kNoCompression) {
    std::cout << "compressed block can not parse now, compress type: "
              << compress_type << std::endl;
    return false;
  }
  return true;
}

bool SSTParser::Parse() {
  if (!in_file_.is_open()) {
    std::cerr << "file not opened: " << in_filename_ << std::endl;
    return false;
  }

  // std::cout << "=== Parsing Footer ===" << std::endl;
  if (!ParseFooter()) {
    std::cerr << "parser footer fail" << std::endl;
    return false;
  }

  // std::cout << "=== Parsing Index Blocks ===" << std::endl;
  //  解析 index block
  ParseIndexBlocks();

  // std::cout << "=== Parsing Meta Blocks ===" << std::endl;
  ParseMetaBlocks();

  ParseSubIndexBlocks();

  // std::cout << "=== Parsing Data Blocks ===" << std::endl;
  ParseDataBlocks(false);
  return true;
}

void SSTParser::Dump() {
  if (!in_file_.is_open()) {
    std::cerr << "file not opened: " << in_filename_ << std::endl;
    return;
  }

  if (!out_file_.is_open()) {
    std::cerr << "file not opened: " << out_filename_ << std::endl;
    return;
  }

  if (!ParseFooter()) {
    return;
  }

  ParseIndexBlocks();
  ParseMetaBlocks();
  ParseSubIndexBlocks();

  out_file_ << "=== SST File Information ===" << std::endl;
  DumpFooter();
  DumpBlock(kMetaIndexBlock, metaindex_block_);
  DumpBlock(kRangeDelBlock, range_del_block_);
  DumpBlock(kPropertiesBlock, properties_block_);
  DumpBlock(kCompressionDictBlock, compress_dict_block_);
  DumpBlock(kFilterPrefix, filter_block_);
  DumpBlock(kTopIndexBlock, index_block_);
  DumpBlock(kSecIndexBlock, sub_index_block_);
  DumpDataBlocks();
}

void SSTParser::DumpFooter() {
  std::stringstream ss;

  ss << "Footer Details" << std::endl;
  ss << "=============================================" << std::endl;
  ss << "  checksum type: " << footer_.checksum_type - 0 << std::endl;
  ss << "  metaindex handle: offset = " << footer_.metaindex_handle.offset
     << ", size = " << footer_.metaindex_handle.size << std::endl;
  ss << "  index handle: offset = " << footer_.index_handle.offset
     << ", size = " << footer_.index_handle.size << std::endl;
  ss << "  version: " << footer_.version << std::endl;
  ss << "  magic number: 0x" << std::hex << footer_.magic_number << std::dec
     << std::endl;

  // std::cout << ss.str();
  out_file_ << ss.str();
}

void SSTParser::DumpBlock(const std::string &block_name, Block &block) {
  std::stringstream ss;
  size_t entry_count = block.GetBlockEntries().size();
  if (entry_count == 0) {
    return;
  }
  if (block_name == kMetaIndexBlock) {
    ss << "\nMeta Index Block Details" << std::endl;
    ss << "=============================================" << std::endl;
  } else if (block_name == kTopIndexBlock) {
    ss << "\nIndex Block Details: KV_Count = " << entry_count << std::endl;
    ss << "=============================================" << std::endl;
  } else if (block_name == kSecIndexBlock) {
    ss << "\nSub Index Block Details: Partition_Count = "
       << sub_index_blocks_.size() << std::endl;
    ss << "=============================================" << std::endl;
  } else if (block_name == kFilterPrefix) { // todo
    ss << "\nFilter Index Block Details: Filter_Count = " << entry_count << std::endl;
    ss << "=============================================" << std::endl;
  } else if (block_name == kPropertiesBlock) {
    ss << "\nProperties Block Details" << std::endl;
    ss << "=============================================" << std::endl;
  } else if (block_name == kRangeDelBlock) {
    ss << "\nRange Deletion Block Details" << std::endl;
    ss << "=============================================" << std::endl;
  } else if (block_name == kCompressionDictBlock) {
    ss << "\nCompresstion Dict Block Details" << std::endl;
    ss << "=============================================" << std::endl;
  }

  if (block_name == kSecIndexBlock) {
    int counter = 0;
    for (auto &index_block : sub_index_blocks_) {
      ss << "Partition # " << counter + 1 << " @ offset = "
         << index_block_.GetBlockEntries().at(counter).handle.offset
         << " block_count = " << index_block.GetBlockEntries().size()
         << std::endl;
      ss << "-------------------------------------" << std::endl;
      ss << index_block.ToString();
      ss << std::endl;
      counter++;
    }
  } else {
    ss << block.ToString();
  }

  // std::cout << ss.str();
  out_file_ << ss.str();
}

void SSTParser::DumpDataBlocks() {
  std::stringstream ss;
  ss << "\nData Block Details" << std::endl;
  ss << "=============================================" << std::endl;
  // std::cout << ss.str();
  out_file_ << ss.str();
  ParseDataBlocks(true);
}

void SSTParser::DumpDataBlock(const DataBlock &data_block,
                              const BlockHandle &handle, uint32_t index) {
  std::stringstream ss;
  ss << "Data Block # " << index + 1 
     << " @ offset = " << handle.offset
     << " size = " << handle.size << std::endl;
  ss << "-------------------------------------" << std::endl;
  ss << data_block.ToString() << std::endl;
  out_file_ << ss.str();
}

std::string SSTParser::GetOutputName(const std::string &block_name) {
  if (block_name == kTopIndexBlock) {
    return "index block";
  } else if (block_name == kSecIndexBlock) {
    return "index block";
  } else if (block_name == kMetaIndexBlock) {
    return "meta index block";
  } else if (block_name == kPropertiesBlock) {
    return "properties block";
  } else if (block_name == kRangeDelBlock) {
    return "range del block";
  } else if (block_name == kDataBlock) {
    return "data block";
  } else if (block_name == kCompressionDictBlock) {
    return "compress dict block";
  } else if (block_name.find(kFilterPrefix) != std::string::npos) {
    return "filter block";
  } else {
    return "block";
  }
}
} // namespace sst
} // namespace sst_log_parser