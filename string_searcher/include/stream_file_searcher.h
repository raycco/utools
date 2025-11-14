#ifndef STREAM_FILE_SEARCHER_H
#define STREAM_FILE_SEARCHER_H

#include "common.h"
#include "thread_safe_queue.h"
#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace string_searcher {

class StreamFileSearcher {
public:
  StreamFileSearcher(std::string_view pattern, bool case_sensitive = true,
                     bool display_progress = false,
                     size_t num_threads = num_threads_default);

  // 流式搜索入口
  std::vector<SearchResult>
  search_streaming(ThreadSafeQueue<BlockData> &block_queue,
                   std::atomic<bool> &stop_reading);

private:
  // 准备搜索模式
  std::string prepare_pattern(std::string_view pattern) const;

  // 工作线程函数
  void search_worker(ThreadSafeQueue<BlockData> &block_queue,
                     std::vector<SearchResult> &all_results,
                     std::mutex &results_mutex, std::atomic<bool> &stop_reading,
                     size_t thread_id);

  // 搜索单个块内部
  std::vector<SearchResult> search_single_block(const BlockData &block);

  // 在数据中查找匹配
  std::optional<uint64_t> find_match(std::string_view data,
                                   uint64_t start_pos) const;

  // 比较字符串（考虑大小写敏感）
  bool compare_strings(std::string_view str1, std::string_view str2) const;

  // 获取上下文
  std::string get_context(std::string_view data, uint64_t match_pos,
                          size_t match_length, uint64_t base_offset,
                          size_t context_size = 16) const;

private:
  std::string pattern_;
  bool case_sensitive_;
  bool display_progress_;
  size_t overlap_size_;
  size_t num_threads_;

  std::atomic<size_t> blocks_processed_{0};
  std::atomic<size_t> matches_found_{0};
};
} // namespace file_searcher
#endif