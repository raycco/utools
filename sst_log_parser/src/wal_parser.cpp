#include "wal_parser.h"
#include "common.h"
#include "string_reader.h"
#include <iostream>
#include <ostream>
#include <sstream>

namespace sst_log_parser {
namespace log {
namespace wal {

WALParser::WALParser(const std::string &in_filename,
                     const std::string &out_filename, bool verify)
    : LogParser(in_filename, out_filename, verify) {}

bool WALParser::ParseRecord(const std::string &record_content, 
                            uint32_t index, uint64_t offset, uint64_t size) {
  WALRecord record;
  record.offset = offset;
  record.size = size;
  std::string record_content_cp = record_content;
  record.batch.sequence = ReadFixed<uint64_t>(record_content_cp);
  record.batch.op_count = ReadFixed<uint32_t>(record_content_cp);
  for (int i = 0; i < record.batch.op_count; i++) {
    Op op;
    op.type = ReadFixed<uint8_t>(record_content_cp);
    switch (op.type) {
    case kTypeColumnFamilyValue:
      ReadVarint<uint32_t>(record_content_cp, op.column_family_id);
    case kTypeValue:
      ReadVarint<uint32_t>(record_content_cp, op.key_length);
      ReadString(record_content_cp, op.key_length, op.key);
      ReadVarint<uint32_t>(record_content_cp, op.value_length);
      ReadString(record_content_cp, op.value_length, op.value);
      break;

    case kTypeColumnFamilyDeletion:
    case kTypeColumnFamilySingleDeletion:
      ReadVarint<uint32_t>(record_content_cp, op.column_family_id);
    case kTypeDeletion:
    case kTypeSingleDeletion:
      ReadVarint<uint32_t>(record_content_cp, op.key_length);
      ReadString(record_content_cp, op.key_length, op.key);
      break;

    case kTypeColumnFamilyRangeDeletion:
      ReadVarint<uint32_t>(record_content_cp, op.column_family_id);
    case kTypeRangeDeletion:
      ReadVarint<uint32_t>(record_content_cp, op.key_length);
      ReadString(record_content_cp, op.key_length, op.key); // begin key
      ReadVarint<uint32_t>(record_content_cp, op.value_length);
      ReadString(record_content_cp, op.value_length, op.value); // end key
      break;

    case kTypeColumnFamilyMerge:
      ReadVarint<uint32_t>(record_content_cp, op.column_family_id);
    case kTypeMerge:
      ReadVarint<uint32_t>(record_content_cp, op.key_length);
      ReadString(record_content_cp, op.key_length, op.key);
      ReadVarint<uint32_t>(record_content_cp, op.value_length);
      ReadString(record_content_cp, op.value_length, op.value);
      break;

    case kTypeColumnFamilyBlobIndex:
      ReadVarint<uint32_t>(record_content_cp, op.column_family_id);
    case kTypeBlobIndex:
      ReadVarint<uint32_t>(record_content_cp, op.key_length);
      ReadString(record_content_cp, op.key_length, op.key);
      ReadVarint<uint32_t>(record_content_cp, op.value_length);
      ReadString(record_content_cp, op.value_length, op.value);
      break;

    case kTypeLogData:
      ReadVarint<uint32_t>(record_content_cp, op.key_length);
      ReadString(record_content_cp, op.key_length, op.key);
      break;

    case kTypeEndPrepareXID:
    case kTypeCommitXID:
    case kTypeRollbackXID:
      ReadVarint<uint32_t>(record_content_cp, op.key_length);
      ReadString(record_content_cp, op.key_length, op.key);
      break;
    case kTypeNoop:
    case kTypeBeginPrepareXID:
    // This indicates that the prepared batch is also persisted in the db.
    // This is used in WritePreparedTxn
    case kTypeBeginPersistedPrepareXID:
    // This is used in WriteUnpreparedTxn
    case kTypeBeginUnprepareXID:
      break;
    }

    record.batch.ops.push_back(op);
  }
  records_.push_back(record);
  return true;
}

void WALParser::Dump() {
  Parse();
  if (!out_file_.is_open()) {
    std::cerr << "file not opened: " << out_filename_ << std::endl;
    return;
  }
  std::stringstream ss;
  ss << "=== WAL File Information ===" << std::endl;
  ss << "Log Details" << std::endl;
  ss << "=============================================" << std::endl;

  int record_count = 0;
  for (auto &record : records_) {
    record_count++;
    ss << "Batch # " << record_count << " @ offset = " << record.offset
       << " size = " << record.size
       << " count = " << record.batch.op_count << std::endl;
    ss << "-------------------------------" << std::endl;
    for (auto &op : record.batch.ops) {
      switch (op.type) {
      case kTypeColumnFamilyValue:
      case kTypeValue:
        ss << "  Op: PUT(" << op.column_family_id << ")" << std::endl;
        ss << "  Escape Key: " << UrlEscape(op.key) << std::endl;
        ss << "  HEX Value: " << ToHexString(op.value) << std::endl;
        ss << "  ---------" << std::endl;
        break;

      case kTypeColumnFamilyDeletion:
      case kTypeColumnFamilySingleDeletion:

      case kTypeDeletion:
      case kTypeSingleDeletion:
        ss << "  Op: DELETE(" << op.column_family_id << ")" << std::endl;
        ss << "  Escape Key: " << UrlEscape(op.key) << std::endl;
        ss << "  ---------" << std::endl;
        break;

      case kTypeColumnFamilyRangeDeletion:

      case kTypeRangeDeletion:
        ss << "  Op: RANGE DELETE(" << op.column_family_id << ")" << std::endl;
        ss << "  Escape Begin Key: " << UrlEscape(op.key) << std::endl;
        ss << "  Escape End Key: " << UrlEscape(op.value) << std::endl;
        ss << "  ---------" << std::endl;
        break;

      case kTypeColumnFamilyMerge:

      case kTypeMerge:
        ss << "  Op: MERGE(" << op.column_family_id << ")" << std::endl;
        ss << "  Escape Key: " << UrlEscape(op.key) << std::endl;
        ss << "  HEX Value: " << ToHexString(op.value) << std::endl;
        ss << "  ---------" << std::endl;
        break;

      case kTypeColumnFamilyBlobIndex:

      case kTypeBlobIndex:

        ss << "  Op: BlobIndex(" << op.column_family_id << ")" << std::endl;
        ss << "  Escape Key: " << UrlEscape(op.key) << std::endl;
        ss << "  HEX Value: " << ToHexString(op.value) << std::endl;
        ss << "  ---------" << std::endl;
        break;

      case kTypeLogData:

        break;

      case kTypeEndPrepareXID:
      case kTypeCommitXID:
      case kTypeRollbackXID:

        ss << "  Op: XID" << std::endl;
        ss << "  Escape Key: " << UrlEscape(op.key) << std::endl;
        ss << "  ---------" << std::endl;
        break;
      case kTypeNoop:
      case kTypeBeginPrepareXID:
      // This indicates that the prepared batch is also persisted in the db.
      // This is used in WritePreparedTxn
      case kTypeBeginPersistedPrepareXID:
      // This is used in WriteUnpreparedTxn
      case kTypeBeginUnprepareXID:
        break;
      }
    }
    ss << std::endl;
  }
  //std::cout << ss.str() << std::endl;
  out_file_ << ss.str() << std::endl;
}

} // namespace wal
} // namespace log
} // namespace sst_log_parser