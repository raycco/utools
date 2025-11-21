#ifndef LOG_PARSER_H
#define LOG_PARSER_H

#include "parser.h"
#include <cstdint>
#include <string>

namespace sst_log_parser {
namespace log {

// check_sum + length + chunk_type
static const uint16_t kHeaderSize = 4 + 2 + 1;
// check_sum + length + chunk_type + log_num
static const uint16_t kRecyclableHeaderSize = 4 + 2 + 1 + 4;

static const uint16_t kBlockSize = 32768;

enum ChunkType : uint8_t {
  // Zero is reserved for preallocated files
  kZeroType = 0,
  kFullType = 1,

  // For fragments
  kFirstType = 2,
  kMiddleType = 3,
  kLastType = 4,

  // For recycled log files
  kRecyclableFullType = 5,
  kRecyclableFirstType = 6,
  kRecyclableMiddleType = 7,
  kRecyclableLastType = 8,
};

class LogParser : public Parser {
public:
  LogParser(const std::string &in_filename, const std::string &out_filename, bool verify);
  virtual ~LogParser();

  virtual bool Parse();
  virtual void Dump() = 0;

protected:
  bool ReadChunk(std::string &block_content, uint64_t offset, uint64_t size,
                 std::string &chunk_content, ChunkType &chunk_type,
                 uint32_t log_num);
  virtual bool ParseRecord(const std::string &record_content, uint32_t index,
                           uint64_t offset, uint64_t size) = 0;
};

} // namespace log
} // namespace sst_log_parser
#endif