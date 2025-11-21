#ifndef META_BLOCKS_H
#define META_BLOCKS_H

#include "block.h"
#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace sst_log_parser {
namespace sst {
// Write meta blocks, metaindex block and footer in the following order.
//    1. [meta block: filter]
//    2. [meta block: index]
//    3. [meta block: compression dictionary]
//    4. [meta block: range deletion tombstone]
//    5. [meta block: properties]
//    6. [metaindex block]
//    7. Footer

const std::string PropertiesNamePrefix = "rocks.";
const std::set<std::string> PropertiesNamesUint64 = {
    "rocksdb.data.size",
    "rocksdb.index.size",
    "rocksdb.index.partitions",
    "rocksdb.top-level.index.size",
    "rocksdb.index.key.is.user.key",
    "rocksdb.index.value.is.delta.encoded",
    "rocksdb.filter.size",
    "rocksdb.raw.key.size",
    "rocksdb.raw.value.size",
    "rocksdb.num.data.blocks",
    "rocksdb.num.entries",
    "rocksdb.deleted.keys",
    "rocksdb.merge.operands",
    "rocksdb.num.range-deletions",
    "rocksdb.format.version",
    "rocksdb.fixed.key.length",
    "rocksdb.column.family.id",
    "rocksdb.creation.time",
    "rocksdb.oldest.key.time"};

const std::set<std::string> PropertiesNamesStr = {
    "rocksdb.filter.policy",
    "rocksdb.column.family.name",
    "rocksdb.comparator",
    "rocksdb.merge.operator",
    "rocksdb.prefix.extractor.name",
    "rocksdb.property.collectors",
    "rocksdb.compression",
    "rocksdb.compression_options",
};

const std::string kIndexType = "rocksdb.block.based.table.index.type";

const std::string kPropertiesBlock = "rocksdb.properties";
// Old property block name for backward compatibility
const std::string kPropertiesBlockOldName = "rocksdb.stats";
const std::string kCompressionDictBlock = "rocksdb.compression_dict";
const std::string kRangeDelBlock = "rocksdb.range_del";
const std::string kFilterPrefix = "filter.";

const std::string kFilterBlockPrefix = "filter.";
const std::string kFullFilterBlockPrefix = "fullfilter.";
const std::string kPartitionedFilterBlockPrefix = "partitionedfilter.";

enum IndexType : char {
  // A space efficient index block that is optimized for
  // binary-search-based index.
  kBinarySearch,

  // The hash index, if enabled, will do the hash lookup when
  // `Options.prefix_extractor` is provided.
  kHashSearch,

  // A two-level index implementation. Both levels are binary search indexes.
  kTwoLevelIndexSearch,
};

class PropertiesBlock : public Block {
private:
  std::map<std::string, uint64_t> uint64_properties_;
  std::map<std::string, std::string> str_properties_;
  std::map<std::string, std::string> user_collected_properties_;

public:
  void ParseProperties(const std::string &block_content,
                       const BlockHandle &handle);
  std::string ToString() const override;
  bool GetIndexType(uint64_t &index_type);
};

class RangeDelBlock : public Block {
public:
  std::string ToString() const override;
};

class CompressionDictBlock : public Block {
public:
  std::string ToString() const override;
};

class FilterBlock : public Block {
private:
public:
  void ParseFilter(const std::string &block_content, const BlockHandle &handle, uint64_t index_type);
  std::string ToString() const override;
};

} // namespace sst
} // namespace sst_log_parser
#endif