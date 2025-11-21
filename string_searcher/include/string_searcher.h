#ifndef FILE_SEARCHER_H
#define FILE_SEARCHER_H

#include "common.h"
#include <string>
#include <vector>

namespace string_searcher {

class StringSearcher {

public:
  StringSearcher(std::string_view file_path, bool case_sensitive = true,
               uint64_t block_size = block_size_default,
               size_t num_threads = num_threads_default,
               size_t max_blocks_in_memory = max_blocks_in_memory_default);

  void search(std::string_view pattern, SearchParam search_param);

private:
  void display_results(const std::vector<SearchResult> &results);

private:
  std::string file_path_;
  bool case_sensitive_;
  uint64_t block_size_;
  size_t overlap_size_;
  size_t num_threads_;
  size_t max_blocks_in_memory_;
};
} // namespace string_searcher
#endif