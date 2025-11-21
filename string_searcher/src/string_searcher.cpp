#include "string_searcher.h"
#include "common.h"
#include "stream_file_reader.h"
#include "stream_file_searcher.h"
#include "utils.h"
#include <atomic>
#include <cstddef>
#include <iostream>
#include <thread>

namespace string_searcher {

StringSearcher::StringSearcher(std::string_view file_path, bool case_sensitive,
                           uint64_t block_size, size_t num_threads,
                           size_t max_blocks_in_memory)
    : file_path_(file_path),
      case_sensitive_(case_sensitive),
      block_size_(block_size),
      num_threads_(num_threads ? num_threads : num_threads_default),
      max_blocks_in_memory_(max_blocks_in_memory) {
  overlap_size_ = overlap_size_default;
}


void StringSearcher::search(std::string_view pattern, SearchParam search_param) {
  std::cout << "file path: " << file_path_ << std::endl;
  if (search_param.pattern_type == BYTE_STR) {
    std::cout << "search pattern: \"" << string2hex(std::string(pattern)) << "\"" << std::endl;
  } else {
    std::cout << "search pattern: \"" << std::string(pattern) << "\"" << std::endl;
  }
  std::cout << "==========================================" << std::endl;

  ThreadSafeQueue<BlockData> block_queue(max_blocks_in_memory_);
  std::atomic<bool> stop_reading{false};
  std::vector<SearchResult> all_results;

  if (overlap_size_ < pattern.size()) {
    overlap_size_ = p2roundup<size_t>(overlap_size_ + pattern.size(), overlap_size_default);
  }

  try {
    StreamFileReader reader(file_path_, search_param,
                block_size_, overlap_size_);
    StreamFileSearcher searcher(pattern, case_sensitive_,
              search_param.display_progress, num_threads_);

    // 启动读取线程
    std::thread reader_thread([&]() {
      try {
        reader.read_blocks_streaming(block_queue, stop_reading);
      } catch (const std::exception &e) {
        std::cerr << "reader thread error: " << e.what() << std::endl;
        stop_reading = true;
      }
      block_queue.shutdown();
    });

    // 在主线程中进行搜索
    all_results = searcher.search_streaming(block_queue, stop_reading);

    // 等待读取线程结束
    if (reader_thread.joinable()) {
      reader_thread.join();
    }

    // 显示最终结果
    display_results(all_results);

  } catch (const std::exception &e) {
    std::cerr << "error: " << e.what() << std::endl;
    stop_reading = true;
    block_queue.shutdown();
  }
}

void StringSearcher::display_results(const std::vector<SearchResult> &results) {
  std::cout << "\n==========================================" << std::endl;
  std::cout << "             search result" << std::endl;
  std::cout << "==========================================" << std::endl;

  if (!results.empty()) {
    for (const auto &result : results) {
      std::cout << "offset: 0x" << std::hex << result.global_offset << std::dec
                << " (" << result.global_offset << ")" << std::endl;

      std::cout << result.context << std::endl;
      std::cout << "------------------------------------------" << std::endl;
    }
  } else {
    std::cout << "no matching string found" << std::endl;
  }
}
} // namespace string_searcher