#include "log_parser.h"
#include "crc32.h"
#include "string_reader.h"

namespace sst_log_parser {
namespace log {

LogParser::LogParser(const std::string &in_filename,
                     const std::string &out_filename, bool verify)
    : Parser(in_filename, out_filename, verify) {}

LogParser::~LogParser() {}

bool LogParser::Parse() {
  if (!in_file_.is_open()) {
    std::cerr << "file not opened: " << in_filename_ << std::endl;
    return false;
  }

  int block_count = 0;
  int record_count = 1;
  uint64_t record_offset = 0, record_size = 0;
  std::string record_content;
  while (!in_file_.eof()) {
    std::string block_content;
    ReadFile(block_count * kBlockSize, kBlockSize, block_content);

    while (!block_content.empty()) {
      std::string chunk_content;
      ChunkType chunk_type;
      uint32_t log_num;
      if (!ReadChunk(block_content, record_offset, 
                  record_size, chunk_content, chunk_type, log_num)) {
        record_offset = record_offset + block_content.size();
        break;
      }

      switch (chunk_type) {
      case kFirstType:
      case kRecyclableFirstType:
      case kMiddleType:
      case kRecyclableMiddleType: {
        record_content.append(chunk_content);
        uint32_t header_size;
        if (chunk_type == kFirstType || chunk_type == kMiddleType) {
          header_size = kHeaderSize;
        } else {
          header_size = kRecyclableHeaderSize;
        }
        record_size = record_size + chunk_content.size() + header_size;
        break;
      }
      case kFullType:
      case kLastType:
      case kRecyclableFullType:
      case kRecyclableLastType: {
        record_content.append(chunk_content);
        uint32_t header_size;
        if (chunk_type == kFullType || chunk_type == kLastType) {
          header_size = kHeaderSize;
        } else {
          header_size = kRecyclableHeaderSize;
        }
        record_size = record_size + chunk_content.size() + header_size;
        ParseRecord(record_content, record_count, record_offset, record_size);
        record_count++;
        record_offset = record_offset + record_size;
        record_content.clear();
        record_size = 0;
        break;
      }
      default:
        std::cerr << "the chunk type can not parse now: " << chunk_type << std::endl;
        break;
      }
    }
    block_count++;
  }
  return true;
}

bool LogParser::ReadChunk(std::string &block_content, uint64_t offset,
                          uint64_t size, std::string &chunk_content,
                          ChunkType &chunk_type, uint32_t log_num) {
  if (block_content.size() < kHeaderSize) {
    return false;
  }
  std::string header = block_content.substr(0, kHeaderSize);
  uint32_t stored_checksum = ReadFixed<uint32_t>(header);
  uint16_t length = ReadFixed<uint16_t>(header);
  chunk_type = ReadFixed<ChunkType>(header);

  uint16_t header_size = kHeaderSize;
  if (chunk_type >= kRecyclableFullType && chunk_type <= kRecyclableLastType) {
    header_size = kRecyclableHeaderSize;
    if (block_content.size() < header_size) {
      return false;
    }
    std::string str_log_num = block_content.substr(7, 4);
    log_num = ReadFixed<uint32_t>(str_log_num);
  }

  if (header_size + length > block_content.size()) {
    return false;
  }

  if (chunk_type == kZeroType && length == 0) {
    return false;
  }

  chunk_content = block_content.substr(6, length + header_size - 6);
  if (verify_) {
    uint32_t unmask_stored_checksum = crc32c::Unmask(stored_checksum);
    uint32_t actual_checksum =
        crc32c::Value(chunk_content.data(), chunk_content.size());
    uint32_t mask_actual_checksum = crc32c::Mask(actual_checksum);
    if (actual_checksum != unmask_stored_checksum) {
      // Drop the rest of the buffer since "length" itself may have
      // been corrupted and if we trust it, we could find some
      // fragment of a real log record that just happens to look
      // like a valid log record.
      std::cerr << "chunk checksum mismatch: expected "
              << actual_checksum << "(store: " << mask_actual_checksum
              << "), got " << unmask_stored_checksum
              << "(store: " << stored_checksum
              << "), offset = " << offset << " size = " << size
              << std::endl;
      return false;
    }
  }
  chunk_content = block_content.substr(header_size, length);
  block_content.erase(0, header_size + length);
  return true;
}

} // namespace log
} // namespace sst_log_parser