#ifndef COMMON_H
#define COMMON_H

#include <cstdint>
#include <memory>
#include <string>
#include <thread>

namespace string_searcher {

static const size_t num_threads_default = std::thread::hardware_concurrency();
// 4MB blocks for streaming read
static const uint64_t block_size_default = 4 * 1024 * 1024;

static const size_t max_blocks_in_memory_default = 10;

static const size_t overlap_size_default = 512;

static const double bluefs_ratio_default = 0.04;
static const uint64_t bluefs_min_size_default = 1 * 1024 * 1024 * 1024;
static const uint64_t bluefs_alloc_size_default = 64 * 1024;

const int display_process_count = 10;
const int result_merge_count = 10;
const size_t max_block_count = 1000000;

struct BluefsParam {
  double bluefs_ratio;
  uint64_t bluefs_min_size;
  uint64_t alloc_size;
};

struct OffsetParam {
  uint64_t offset;
  uint64_t size;
};

enum SearchType {
  SEARCH_IN_ENTIRE_FILE,
  SEARCH_IN_BLUEFS,
  SEARCH_BY_OFFSET
};

enum PatternType {
  BYTE_STR,
  TEXT_STR
};

struct SearchParam {
  bool display_progress = false;
  PatternType pattern_type = BYTE_STR;
  SearchType search_type = SEARCH_IN_ENTIRE_FILE;
  union {
    BluefsParam bluefs_param;
    OffsetParam offset_param;
  };
};

struct Config {
  bool show_version = false;
  bool show_help = false;
  std::string file_path = "";
  std::string search_pattern = "";
  bool case_sensitive = true;
  uint64_t block_size = block_size_default;
  size_t num_threads = num_threads_default;
  size_t max_blocks = max_blocks_in_memory_default;
  SearchParam search_param;
};


struct BlockData {
  uint64_t offset;
  uint64_t actual_size;
  std::unique_ptr<char[]> data;
  size_t block_index;
  bool is_last_block;
};

struct FileInfo {
  uintmax_t size;
  bool is_block_device;
  bool is_regular_file;
  bool is_symbolic_link;
  std::string resolved_path;
  std::string file_type;
};

struct SearchResult {
  uint64_t global_offset;
  size_t block_index;
  std::string context;
  std::string matched_string;
  bool is_overlap_match;
  bool is_cross_block_match;

  bool operator<(const SearchResult &other) const {
    return global_offset < other.global_offset;
  }
};

} // namespace string_searcher
#endif