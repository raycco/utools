#ifndef MANIFEST_PARSER_H
#define MANIFEST_PARSER_H

#include "log_parser.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace sst_log_parser {
namespace log {
namespace manifest {

enum Tag : uint32_t {
  kComparator = 1,
  kLogNumber = 2,
  kNextFileNumber = 3,
  kLastSequence = 4,
  kCompactPointer = 5,
  kDeletedFile = 6,
  kNewFile = 7,
  // 8 was used for large value refs
  kPrevLogNumber = 9,
  kMinLogNumberToKeep = 10,

  // these are new formats divergent from open source leveldb
  kNewFile2 = 100,
  kNewFile3 = 102,
  kNewFile4 = 103,     // 4th (the latest) format version of adding files
  kColumnFamily = 200, // specify column family for version edit
  kColumnFamilyAdd = 201,
  kColumnFamilyDrop = 202,
  kMaxColumnFamily = 203,

  kInAtomicGroup = 300,
};

const std::string kTagComparator = "comparator_name";
const std::string kTagLogNum = "log_number";
const std::string kTagNextFileNum = "next_file_num";
const std::string kTagLastSeq = "last_sequence";

const std::string kTagDelFileLevel = "del_file_level";
const std::string kTagDelFileNum = "del_file_num";

const std::string kTagPrevLogNum = "pre_log_num";

const std::string kTagNewFileLevel = "new_file_level";
const std::string kTagNewFileNum = "new_file_num";
const std::string kTagNewFileSize = "new_file_size";
const std::string kTagNewFileKeySmallest = "key_smallest";
const std::string kTagNewFileKeyLargest = "key_largest";
const std::string kTagNewFileSeqNoSmallest = "seqno_smallest";
const std::string kTagNewFileSeqNoLargest = "seqno_largest";

struct TagEntry {
  uint32_t tag;
  std::map<std::string, std::string> kv;
};

struct ManifestRecord {
  uint64_t offset;
  uint64_t size;
  std::vector<TagEntry> entries;

  ManifestRecord() : offset(0), size(0) {}
};

class ManifestParser : public LogParser {
public:
  ManifestParser(const std::string &in_filename,
                 const std::string &out_filename, bool verify);

  void Dump() override;

protected:
  bool ParseRecord(const std::string &record_content, uint32_t index,
                   uint64_t offset, uint64_t size) override;

private:
  std::string ParseInternalKey(const std::string &key);

private:
  std::vector<ManifestRecord> records_;
};

} // namespace manifest
} // namespace log
} // namespace sst_log_parser

#endif