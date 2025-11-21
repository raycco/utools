#ifndef DATA_BLOCK_H
#define DATA_BLOCK_H

#include "block.h"

namespace sst_log_parser {
namespace sst {

const std::string kDataBlock = "rocksdb.data";

class DataBlock : public Block {
public:
  std::string ToString() const override;
  void ClearBlockEntries();
};

} // namespace sst
} // namespace sst_log_parser
#endif