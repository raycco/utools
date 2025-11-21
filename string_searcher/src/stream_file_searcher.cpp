#include "stream_file_searcher.h"
#include "common.h"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <set>
#include <thread>

namespace string_searcher {
StreamFileSearcher::StreamFileSearcher(std::string_view pattern,
                                       bool case_sensitive,
                                       bool display_progress,
                                       size_t num_threads)
    : case_sensitive_(case_sensitive),
      display_progress_(display_progress),
      num_threads_(num_threads ? num_threads : num_threads_default) {
  pattern_ = prepare_pattern(pattern);
}

// 流式搜索入口
std::vector<SearchResult>
StreamFileSearcher::search_streaming(ThreadSafeQueue<BlockData> &block_queue,
                                     std::atomic<bool> &stop_reading) {
  std::vector<SearchResult> all_results;
  std::mutex results_mutex;
  std::vector<std::thread> workers;

  std::cout << "multi thread search, number threads: " << num_threads_ << std::endl;

  // 重置计数器
  blocks_processed_ = 0;
  matches_found_ = 0;

  auto start_time = std::chrono::high_resolution_clock::now();

  // 启动工作线程
  for (size_t i = 0; i < num_threads_; ++i) {
    workers.emplace_back([&, i]() {
      search_worker(block_queue, all_results, results_mutex, stop_reading, i);
    });
  }

  // 等待所有工作线程完成
  for (auto &worker : workers) {
    if (worker.joinable()) {
      worker.join();
    }
  }

  auto end_time = std::chrono::high_resolution_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
      end_time - start_time);

  std::cout << "matches found: " << all_results.size()  << std::endl;
  std::set<uint64_t> offsets;
  all_results.erase(
      std::remove_if(all_results.begin(), all_results.end(),
                     [&](const SearchResult &result) {
                       return !offsets.insert(result.global_offset).second;
                     }),
      all_results.end());

  std::cout << "search complete cost: " << duration.count() << "ms" << std::endl;
  std::cout << "process blocks: " << blocks_processed_ << std::endl;
  std::cout << "matches found: " << all_results.size()  << std::endl;

  return all_results;
}

// 准备搜索模式
std::string
StreamFileSearcher::prepare_pattern(std::string_view pattern) const {
  std::cout << "case sensitive: " << case_sensitive_ << std::endl;
  if (case_sensitive_) {
    return std::string(pattern);
  }

  std::string result(pattern);
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return result;
}

// 工作线程函数
void StreamFileSearcher::search_worker(ThreadSafeQueue<BlockData> &block_queue,
                                       std::vector<SearchResult> &all_results,
                                       std::mutex &results_mutex,
                                       std::atomic<bool> &stop_reading,
                                       size_t thread_id) {
  std::vector<SearchResult> thread_results;

  while (!stop_reading) {
    BlockData block;
    if (!block_queue.pop(block)) {
      break; // 队列关闭且为空
    }

    // 搜索当前块
    auto block_results = search_single_block(block);
    thread_results.insert(thread_results.end(),
                          std::make_move_iterator(block_results.begin()),
                          std::make_move_iterator(block_results.end()));

    // 更新进度
    size_t processed = ++blocks_processed_;
    if (display_progress_ && processed % display_process_count == 0) {
      std::lock_guard<std::mutex> lock(results_mutex);
      std::cout << "\rthread_id: " << thread_id 
                << ", search progress: processed " << processed
                << ", queue size: " << block_queue.size() << std::flush;
      std::cout << std::endl;
    }

    // 定期合并结果以减少锁竞争
    if (thread_results.size() >= result_merge_count) {
      std::lock_guard<std::mutex> lock(results_mutex);
      all_results.insert(all_results.end(),
                         std::make_move_iterator(thread_results.begin()),
                         std::make_move_iterator(thread_results.end()));
      thread_results.clear();
    }
  }

  // 合并剩余结果
  if (!thread_results.empty()) {
    std::lock_guard<std::mutex> lock(results_mutex);
    all_results.insert(all_results.end(),
                       std::make_move_iterator(thread_results.begin()),
                       std::make_move_iterator(thread_results.end()));
  }
}

// 搜索单个块内部
std::vector<SearchResult>
StreamFileSearcher::search_single_block(const BlockData &block) {
  std::vector<SearchResult> results;

  // 计算有效数据区域（排除搭接区域）
  size_t search_end = block.actual_size;
  /*if (!block.is_last_block) {
    search_end = std::min(search_end, block.actual_size - overlap_size_);
  }*/

  /*std::cout << "block_data  " << block.block_index 
      << " offset " << block.offset 
      << " size " << block.actual_size << std::endl;*/

  if (search_end < pattern_.length()) {
    return results;
  }

  std::string_view block_data(block.data.get(), search_end);

  uint64_t pos = 0;
  while (pos <= search_end - pattern_.length()) {
    auto match_pos = find_match(block_data, pos);
    if (!match_pos.has_value()) {
      break;
    }

    SearchResult result;
    result.global_offset = block.offset + match_pos.value();
    result.block_index = block.block_index;
    result.matched_string = pattern_;
    result.is_overlap_match = false;
    result.is_cross_block_match = false;
    result.context = get_context(block_data, match_pos.value(),
                                 pattern_.length(), block.offset);

    results.push_back(std::move(result));
    matches_found_++;

    pos = match_pos.value() + 1;
  }

  return results;
}

// 在数据中查找匹配
std::optional<uint64_t> StreamFileSearcher::find_match(std::string_view data,
                                                     uint64_t start_pos) const {
  for (uint64_t i = start_pos; i <= data.length() - pattern_.length(); ++i) {
    std::string_view test_data(data.data() + i, pattern_.length());
    if (compare_strings(test_data, std::string_view(pattern_))) {
      return i;
    }
  }
  return std::nullopt;
}

// 比较字符串（考虑大小写敏感）
bool StreamFileSearcher::compare_strings(std::string_view str1,
                                         std::string_view str2) const {
  if (str1.length() != str2.length()) {
    return false;
  }

  if (case_sensitive_) {
    return std::equal(str1.begin(), str1.end(), str2.begin());
  } else {
    return std::equal(
        str1.begin(), str1.end(), str2.begin(),
        [](char a, char b) { return std::tolower(a) == std::tolower(b); });
  }
}

// 获取上下文
std::string StreamFileSearcher::get_context(std::string_view data,
                                            uint64_t match_pos,
                                            size_t match_length,
                                            uint64_t base_offset,
                                            size_t context_size) const {
  uint64_t start = (match_pos > context_size) ? match_pos - context_size : 0;
  uint64_t end = std::min(match_pos + match_length + context_size, data.length());
  std::unique_ptr<unsigned char[]> context_buffer = std::make_unique<unsigned char[]>(end - start);
  std::memcpy(context_buffer.get(), data.data() + start, end - start);

  std::string context;
  std::stringstream ss;
  for (size_t i = 0; i < end - start; ++i) {
    unsigned char c = context_buffer[i];
    if (i % context_size == 0) {
      ss << "\n" << std::hex << std::setw(8) << std::setfill('0') << base_offset + start + i << " ";
    }
    ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c) << " ";
  }
  context = ss.str();

  return context;
}
} // namespace string_searcher