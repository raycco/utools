#ifndef SST_PARSER_H
#define SST_PARSER_H

#include "data_block.h"
#include "footer.h"
#include "index_block.h"
#include "meta_blocks.h"
#include "parser.h"
#include <cstdint>
#include <string>
#include <vector>

namespace sst_log_parser {
namespace sst {

enum ChecksumType : char {
  kNoChecksum = 0x0,
  kCRC32c = 0x1,
  kxxHash = 0x2,
  kxxHash64 = 0x3,
};

enum CompressionType : unsigned char {
  // NOTE: do not change the values of existing entries, as these are
  // part of the persistent format on disk.
  kNoCompression = 0x0,
  kSnappyCompression = 0x1,
  kZlibCompression = 0x2,
  kBZip2Compression = 0x3,
  kLZ4Compression = 0x4,
  kLZ4HCCompression = 0x5,
  kXpressCompression = 0x6,
  kZSTD = 0x7,

  // Only use kZSTDNotFinalCompression if you have to use ZSTD lib older than
  // 0.8.0 or consider a possibility of downgrading the service or copying
  // the database files to another service running with an older version of
  // RocksDB that doesn't have kZSTD. Otherwise, you should use kZSTD. We will
  // eventually remove the option from the public API.
  kZSTDNotFinalCompression = 0x40,

  // kDisableCompressionOption is used to disable some compression options.
  kDisableCompressionOption = 0xff,
};

class SSTParser : public Parser {

public:
  SSTParser(const std::string &in_filename, const std::string &out_filename, bool verify);

  bool Parse() override;
  void Dump() override;

  bool ParseFooter();
  bool ParseIndexBlocks();
  bool ParseSubIndexBlocks();
  bool ParseMetaBlocks();
  bool ParseDataBlocks(bool dump);

private:
  bool ParseBlock(const std::string &block_name, const BlockHandle &handle, bool dump = false);
  bool VerifyBlock(const std::string &block_name,
                   const std::string &block_content,
                   const BlockHandle &handle);

  bool UncompressBlock(const std::string &compress_block_content,
                       CompressionType compress_type,
                       std::string &uncompress_block_content);

  void DumpFooter();
  void DumpBlock(const std::string &block_name, Block &block);

  void DumpDataBlocks();
  void DumpDataBlock(const DataBlock &data_block, const BlockHandle &handle,
                     uint32_t index);

  std::string GetOutputName(const std::string &block_name);

private:
  Footer footer_;
  IndexBlock index_block_;
  IndexBlock sub_index_block_;
  std::vector<IndexBlock> sub_index_blocks_;
  IndexBlock metaindex_block_;
  FilterBlock filter_block_;
  PropertiesBlock properties_block_;
  RangeDelBlock range_del_block_;
  CompressionDictBlock compress_dict_block_;
  DataBlock data_block_;
  // std::vector<DataBlock> data_blocks_;
};

} // namespace sst
} // namespace sst_log_parser
#endif