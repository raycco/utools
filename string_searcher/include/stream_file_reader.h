#ifndef STREAM_FILE_READER_H
#define STREAM_FILE_READER_H

#include "common.h"
#include "thread_safe_queue.h"
#include <cstddef>
#include <filesystem>

namespace string_searcher {

namespace fs = std::filesystem;

class StreamFileReader {

public:
  StreamFileReader(std::string_view file_path, SearchParam search_param,
                   uint64_t block_size = block_size_default,
                   size_t overlap_size = overlap_size_default);

  // 解析文件路径，处理多级符号链接
  static fs::path resolve_file_path(std::string_view path);

  // 获取文件信息
  FileInfo get_file_info() const;

  // 流式读取文件块
  void read_blocks_streaming(ThreadSafeQueue<BlockData> &block_queue,
                             std::atomic<bool> &stop_reading);

private:
  int get_file_size(const std::string &file_path, uint64_t &size) const;

  int calc_bluefs_initial_space(uint64_t file_size, uint64_t &offset, uint64_t &size) const;

  std::string get_file_type(const fs::path &path) const;

  BlockData read_single_block(int fd, uint64_t offset, uint64_t size,
                              size_t block_index, bool is_last_block) const;

  void read_blocks_until_eof(ThreadSafeQueue<BlockData> &block_queue,
                             std::atomic<bool> &stop_reading,
                             const fs::path &resolved_path) const;

private:
  fs::path file_path_;
  uint64_t block_size_;
  size_t overlap_size_;
  SearchParam search_param_;
};
} // namespace string_searcher
#endif