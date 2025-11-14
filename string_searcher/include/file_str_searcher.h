#ifndef FILE_STR_SEARCHER_H
#define FILE_STR_SEARCHER_H

#include <cstdint>
#include <string>
#include <vector>

namespace file_str_searcher {

class FileStrSearcher {

// 8MB buffer for efficient reading
static const uint64_t kBufferSize = 8 * 1024 * 1024;

public:
  FileStrSearcher(const std::string &device_path,
                      bool case_sensitive = true);

  void SetOffsetSize(uint64_t offset, uint64_t size);
  void SetAllocSize(uint64_t alloc_size, double ratio, uint64_t min_size);

  std::vector<uint64_t> Search(const std::string &pattern);

  void SearchAndDisplay(const std::string &pattern, int context_bytes = 16);

private:
  std::string GetActualPath(const std::string &origin_path);
  void SearchInBuffer(const char *buffer, uint64_t buffer_size,
                      const std::string &pattern, uint64_t base_offset,
                      std::vector<uint64_t> &positions);

  void DisplayContext(int fd, uint64_t position, uint64_t pattern_length,
                      int context_bytes);
  void CalcBluefsSpace();

  std::string ToLower(const std::string &str);
  char ToLower(char c);

private:
  std::string device_path_;
  bool case_sensitive_;
  uint64_t device_size_;

  uint64_t search_offset_;
  uint64_t search_size_;

  uint64_t alloc_size_;
  double bluefs_ratio_;
  uint64_t bluefs_min_size_;
  bool need_calc_offset_ = false;
};
} // namespace block_dev_str_searcher

#endif