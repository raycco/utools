#ifndef INDEX_BLOCK_H
#define INDEX_BLOCK_H

#include "block.h"

namespace sst_log_parser {
namespace sst {
const std::string kTopIndexBlock = "rocksdb.top-index";
const std::string kSecIndexBlock = "rocksdb.sec-index";
const std::string kMetaIndexBlock = "rocksdb.metaindex";

class IndexBlock : public Block {
public:
  std::string ToString() const override;
  void ClearBlockEntries();
};
} // namespace sst
} // namespace sst_log_parser
#endif