#include "manifest_parser.h"
#include "string_reader.h"
#include <iostream>
#include <sstream>

namespace sst_log_parser {
namespace log {
namespace manifest {

ManifestParser::ManifestParser(const std::string &in_filename,
                               const std::string &out_filename, bool verify)
    : LogParser(in_filename, out_filename, verify) {}

bool ManifestParser::ParseRecord(const std::string &record_content,
                                 uint32_t index, uint64_t offset,
                                 uint64_t size) {
  ManifestRecord record;
  record.offset = offset;
  record.size = size;
  std::string record_content_cp = record_content;
  uint32_t length;
  while (!record_content_cp.empty()) {
    TagEntry entry;
    ReadVarint<uint32_t>(record_content_cp, entry.tag);

    switch (entry.tag) {
    case kComparator: {
      std::string comparator_name;
      ReadVarint<uint32_t>(record_content_cp, length);
      ReadString(record_content_cp, length, comparator_name);
      entry.kv[kTagComparator] = comparator_name;
      break;
    }

    case kLogNumber: {
      uint64_t log_num;
      ReadVarint<uint64_t>(record_content_cp, log_num);
      entry.kv[kTagLogNum] = std::to_string(log_num);
      break;
    }
    case kNextFileNumber: {
      uint64_t next_file_num;
      ReadVarint<uint64_t>(record_content_cp, next_file_num);
      entry.kv[kTagNextFileNum] = std::to_string(next_file_num);
      break;
    }
    case kLastSequence: {
      uint64_t last_sequence;
      ReadVarint<uint64_t>(record_content_cp, last_sequence);
      entry.kv[kTagLastSeq] = std::to_string(last_sequence);
      break;
    }
    case kDeletedFile: {
      uint32_t level;
      uint64_t number;
      ReadVarint<uint32_t>(record_content_cp, level);
      ReadVarint<uint64_t>(record_content_cp, number);
      entry.kv[kTagDelFileLevel] = std::to_string(level);
      entry.kv[kTagDelFileNum] = std::to_string(number);
      break;
    }
    case kPrevLogNumber: {
      uint64_t pre_log_num;
      ReadVarint<uint64_t>(record_content_cp, pre_log_num);
      entry.kv[kTagPrevLogNum] = std::to_string(pre_log_num);
      break;
    }
    case kNewFile2: {
      uint32_t level;
      uint64_t number;
      uint64_t file_size;
      uint64_t smallest_seqno;
      uint64_t largest_seqno;
      ReadVarint<uint32_t>(record_content_cp, level);
      ReadVarint<uint64_t>(record_content_cp, number);
      ReadVarint<uint64_t>(record_content_cp, file_size);
      entry.kv[kTagNewFileLevel] = std::to_string(level);
      entry.kv[kTagNewFileNum] = std::to_string(number);
      entry.kv[kTagNewFileSize] = std::to_string(file_size);

      std::string smallest_key;
      std::string largest_key;
      uint32_t key_length;
      ReadVarint<uint32_t>(record_content_cp, key_length);
      ReadString(record_content_cp, key_length, smallest_key);
      ReadVarint<uint32_t>(record_content_cp, key_length);
      ReadString(record_content_cp, key_length, largest_key);

      entry.kv[kTagNewFileKeySmallest] = ParseInternalKey(smallest_key);
      entry.kv[kTagNewFileKeyLargest] = ParseInternalKey(largest_key);

      ReadVarint<uint64_t>(record_content_cp, smallest_seqno);
      ReadVarint<uint64_t>(record_content_cp, largest_seqno);
      entry.kv[kTagNewFileSeqNoSmallest] = std::to_string(smallest_seqno);
      entry.kv[kTagNewFileSeqNoLargest] = std::to_string(largest_seqno);
      break;
    }
    default:
      break;
    }
    record.entries.push_back(entry);
  }

  records_.push_back(record);
  return true;
}

std::string ManifestParser::ParseInternalKey(const std::string &key) {
  std::string key_cp = key;
  std::string user_key;
  ReadString(key_cp, key_cp.size() - 8, user_key);
  uint64_t seq_and_type = ReadFixed<uint64_t>(key_cp);
  uint8_t op_type = seq_and_type & 0xFF;
  uint64_t sequence = seq_and_type >> 8;

  return user_key + ":" + std::to_string(sequence) + ":" + std::to_string(op_type);
}

void ManifestParser::Dump() {
  Parse();
  if (!out_file_.is_open()) {
    std::cerr << "file not opened: " << out_filename_ << std::endl;
    return;
  }
  std::stringstream ss;
  ss << "=== Manifest File Information ===" << std::endl;
  ss << "Manifest Details" << std::endl;
  ss << "=============================================" << std::endl;

  int count = 0;
  for (auto &record : records_) {
    count++;
    ss << "VersionEdit # " << count << " @ offset = " << record.offset
       << " size = " << record.size << std::endl;
    ss << "-------------------------------" << std::endl;
    for (auto &entry : record.entries) {
      for (auto &pair : entry.kv) {
        ss << "  " << pair.first << ": " << pair.second << std::endl;
      }
      ss << "  ---------" << std::endl;
    }
    ss << std::endl;
  }
  // std::cout << ss.str();
  out_file_ << ss.str() << std::endl;
}

} // namespace manifest
} // namespace log
} // namespace sst_log_parser