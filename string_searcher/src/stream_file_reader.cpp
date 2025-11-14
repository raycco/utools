#include "stream_file_reader.h"
#include "common.h"
#include "utils.h"
#include <atomic>
#include <cstddef>
#include <iostream>
#include <thread>

#ifdef __linux__
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fs.h>
#include <poll.h>
#endif

namespace string_searcher {

StreamFileReader::StreamFileReader(
    std::string_view file_path,
    SearchParam search_param,
    size_t block_size,
    size_t overlap_size)
    : file_path_(file_path),
      search_param_(search_param),
      block_size_(block_size),
      overlap_size_(overlap_size) {

}

// 解析文件路径，处理多级符号链接
fs::path StreamFileReader::resolve_file_path(std::string_view path) {
  fs::path file_path(path);

  try {
    if (!fs::exists(file_path)) {
      return file_path; // 让调用者处理不存在的文件
    }

    // 解析所有级别的符号链接
    int max_links = 32; // 防止无限循环
    while (fs::is_symlink(file_path) && max_links-- > 0) {
      auto target = fs::read_symlink(file_path);
      std::cout << "parse symlink path: " << file_path << " -> " << target << std::endl;

      if (target.is_absolute()) {
        file_path = target;
      } else {
        file_path = file_path.parent_path() / target;
      }

      // 规范化路径
      if (fs::exists(file_path)) {
        file_path = fs::canonical(file_path);
      }
    }

    if (max_links <= 0) {
      throw std::runtime_error("resolve symlink file path may endless loop");
    }

  } catch (const fs::filesystem_error &e) {
    std::cerr << "resolve_file_path error: " << e.what() << std::endl;
  }

  return file_path;
}

#ifdef __linux__
int StreamFileReader::get_file_size(const std::string &file_path, uint64_t &size) const
{
  int fd = ::open(file_path.c_str(), O_RDONLY);
#ifdef BLKGETSIZE64
  int ret = ::ioctl(fd, BLKGETSIZE64, &size);
#elif defined(BLKGETSIZE)
  unsigned long sectors = 0;
  int ret = ::ioctl(fd, BLKGETSIZE, &sectors);
  size = sectors * 512ULL;
#else
  std::cout << "Linux configuration error (get_size)" << std::endl;
#endif
  ::close(fd);
  if (ret < 0)
    ret = -errno;
  return ret;
}
#else
int StreamFileReader::get_file_size(const std::string &file_path, uint64_t &size) const {
  return -1;
}
#endif

// 获取文件信息
FileInfo StreamFileReader::get_file_info() const {
  FileInfo info;

  auto resolved_path = resolve_file_path(file_path_.string());

  if (!fs::exists(resolved_path)) {
    throw std::runtime_error("file not exist: " + resolved_path.string());
  }

  info.resolved_path = resolved_path.string();
  info.is_block_device = fs::is_block_file(resolved_path);
  info.is_regular_file = fs::is_regular_file(resolved_path);
  info.is_symbolic_link = fs::is_symlink(file_path_);
  info.file_type = get_file_type(resolved_path);

  try {
    info.size = fs::file_size(resolved_path);
  } catch (const fs::filesystem_error &e) {
    std::cerr << "warning: can not get the file size by fs: " << e.what() << std::endl;
    info.size = 0;
  }

  if (info.size == 0) {
    int err_code = get_file_size(resolved_path.string(), info.size);
    if (err_code < 0) {
      std::cerr << "error: can not get the file size by ioctl: " << err_code << std::endl;
      info.size = 0;
    }
  }

  return info;
}

int StreamFileReader::calc_bluefs_initial_space(uint64_t file_size, uint64_t &offset, uint64_t &size) const {
  uint64_t initial = file_size * search_param_.bluefs_param.bluefs_ratio;
  initial = std::max(initial, search_param_.bluefs_param.bluefs_min_size);
  // align to bluefs's alloc_size
  initial = p2roundup(initial, search_param_.bluefs_param.alloc_size);
  // put bluefs in the middle of the device in case it is an HDD
  uint64_t start = p2align((file_size - initial) / 2, search_param_.bluefs_param.alloc_size);
  // avoiding superblock overwrite
  start = std::max(search_param_.bluefs_param.alloc_size, start);

  offset = start;
  size = initial;
  return 0;
}

// 流式读取文件块
void StreamFileReader::read_blocks_streaming(
    ThreadSafeQueue<BlockData> &block_queue, std::atomic<bool> &stop_reading) {
  auto file_info = get_file_info();
  auto resolved_path = resolve_file_path(file_path_.string());

  std::cout << "stream read file: " << file_info.resolved_path << std::endl;
  std::cout << "file type: " << file_info.file_type << std::endl;
  std::cout << "file size: " << format_size(file_info.size) << std::endl;
  std::cout << "block size: " << format_size(block_size_) << std::endl;

  if (file_info.size == 0) {
    std::cout << "unknown file size, read until eof" << std::endl;
    read_blocks_until_eof(block_queue, stop_reading, resolved_path);
    return;
  }
  uint64_t search_offset = 0, search_size = 0;
  if (search_param_.search_type == SEARCH_BY_OFFSET) {
    search_offset = search_param_.offset_param.offset;
    search_size = search_param_.offset_param.size;
  } else if (search_param_.search_type == SEARCH_IN_BLUEFS){
    calc_bluefs_initial_space(file_info.size, search_offset, search_size);
  }

  // 计算实际搜索范围
  uint64_t actual_end;
  if (search_offset > 0) {
    if (search_size == 0) {
      search_size = file_info.size - search_offset;
    }
    actual_end = std::min(search_offset + search_size, file_info.size);
  } else {
    actual_end = file_info.size;
    search_size = file_info.size;
  }
  
  uint64_t total_blocks = (search_size + block_size_ - 1) / block_size_;

  std::cout << "search offset: 0x" << std::hex << search_offset 
            << std::dec << " (" << search_offset << ")" << std::endl;
  std::cout << "search size: 0x" << std::hex << search_size 
            << std::dec << " (" << format_size(search_size) << ")" << std::endl;
  std::cout << "total blocks: " << total_blocks << std::endl;

#ifdef __linux__
  int fd = ::open(resolved_path.c_str(), O_RDONLY);
  if (fd == -1) {
    throw std::system_error(errno, std::system_category(),
                            "can not open file: " + resolved_path.string());
  }

  // 使用RAII确保文件描述符关闭
  struct FileCloser {
    int fd_;
    ~FileCloser() {
      if (fd_ != -1)
        ::close(fd_);
    }
  } closer{fd};

  for (size_t block_idx = 0; block_idx < total_blocks && !stop_reading; ++block_idx) {

    if (stop_reading)
      break;

    uint64_t offset = search_offset + block_idx * block_size_;
    uint64_t read_size = block_size_;
    bool is_last_block = (block_idx == total_blocks - 1);

    if (offset + read_size > actual_end) {
      read_size = actual_end - offset;
    }

    // 如果不是最后一个块，增加搭接区域
    if (!is_last_block) {
      read_size += overlap_size_;
      read_size = std::min(read_size, actual_end - offset);
    }

    auto block_data =
        read_single_block(fd, offset, read_size, block_idx, is_last_block);
    if (block_data.actual_size > 0) {
      block_queue.push(std::move(block_data));
    } else {
      break;
    }

    /*std::cout << "block_data  " << block_idx 
      << " offset " << block_data.offset 
      << " size " << block_data.actual_size << std::endl;*/

    // 显示进度
    if (search_param_.display_progress && (block_idx % 10 == 0 || is_last_block)) {
      double progress = static_cast<double>(block_idx + 1) / total_blocks * 100;
      std::cout << "\rread progress: " << std::fixed << std::setprecision(1)
                << progress << "% (" << block_idx + 1 << "/" << total_blocks
                << ") queue size: " << block_queue.size() << std::flush;
      std::cout << std::endl;
    }
  }
#else
  std::ifstream file(resolved_path, std::ios::binary);
  if (!file) {
    throw std::runtime_error("can not open file: " + resolved_path.string());
  }

  for (size_t block_idx = 0; block_idx < total_blocks && !stop_reading;
       ++block_idx) {
    while (block_queue.size() >= max_blocks_in_memory_ && !stop_reading) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (stop_reading)
      break;

    size_t offset = search_offset_ + block_idx * block_size_;
    size_t read_size = block_size_;
    bool is_last_block = (block_idx == total_blocks - 1);

    if (offset + read_size > actual_end) {
      read_size = actual_end - offset;
    }

    if (!is_last_block) {
      read_size += overlap_size_;
      read_size = std::min(read_size, actual_end - offset);
    }

    auto block_data =
        read_single_block(file, offset, read_size, block_idx, is_last_block);
    if (block_data.actual_size > 0) {
      block_queue.push(std::move(block_data));
    } else {
      break;
    }

    if (block_idx % 10 == 0 || is_last_block) {
      double progress = static_cast<double>(block_idx + 1) / total_blocks * 100;
      std::cout << "\rread progress: " << std::fixed << std::setprecision(1)
                << progress << "% (" << block_idx + 1 << "/" << total_blocks
                << ") queue size: " << block_queue.size() << std::flush;
    }
  }
#endif

  std::cout << std::endl << "read file complete" << std::endl;
}

std::string StreamFileReader::get_file_type(const fs::path &path) const {
  try {
    if (fs::is_block_file(path))
      return "block";
    if (fs::is_character_file(path))
      return "char";
    if (fs::is_directory(path))
      return "directory";
    if (fs::is_fifo(path))
      return "fifo";
    if (fs::is_socket(path))
      return "socket";
    if (fs::is_symlink(path))
      return "symlink";
    if (fs::is_regular_file(path))
      return "regular";
    return "unknown";
  } catch (...) {
    return "unknown";
  }
}

#ifdef __linux__
BlockData StreamFileReader::read_single_block(int fd, uint64_t offset,
                                              uint64_t size, size_t block_index,
                                              bool is_last_block) const {
  BlockData block;
  block.offset = offset;
  block.block_index = block_index;
  block.is_last_block = is_last_block;
  block.data = std::make_unique<char[]>(size);

  ssize_t bytes_read;

  int flags = fcntl(fd, F_GETFL, 0);
  fcntl(fd, F_SETFL, flags | O_NONBLOCK);

  struct pollfd pfd;
  pfd.fd = fd;
  pfd.events = POLLIN;

  // 等待数据可读
  int poll_result = poll(&pfd, 1, 10000);

  if (poll_result > 0) {
    // 数据可读，执行pread
    bytes_read = ::pread(fd, block.data.get(), size, offset);
  } else if (poll_result == 0) {
    throw std::system_error(errno, std::system_category(), "read file timeout");
  } else {
    throw std::system_error(errno, std::system_category(), "read file failed");
  }

  //ssize_t bytes_read = ::pread(fd, block.data.get(), size, offset);

  if (bytes_read == -1) {
    throw std::system_error(errno, std::system_category(), "read file failed");
  }

  block.actual_size = bytes_read;
  return block;
}
#else
BlockData StreamFileReader::read_single_block(std::ifstream &file,
                                              uint64_t offset, uint64_t size,
                                              size_t block_index,
                                              bool is_last_block) const {
  BlockData block;
  block.offset = offset;
  block.block_index = block_index;
  block.is_last_block = is_last_block;
  block.data = std::make_unique<char[]>(size);

  file.seekg(offset);
  file.read(block.data.get(), size);
  block.actual_size = file.gcount();

  return block;
}
#endif

void StreamFileReader::read_blocks_until_eof(
    ThreadSafeQueue<BlockData> &block_queue, std::atomic<bool> &stop_reading,
    const fs::path &resolved_path) const {
#ifdef __linux__
  int fd = ::open(resolved_path.c_str(), O_RDONLY);
  if (fd == -1) {
    throw std::system_error(errno, std::system_category(), "can not open file");
  }

  struct FileCloser {
    int fd_;
    ~FileCloser() {
      if (fd_ != -1)
        ::close(fd_);
    }
  } closer{fd};

  uint64_t offset = 0;
  size_t block_index = 0;

  while (!stop_reading) {

    if (stop_reading)
      break;

    BlockData block;
    block.offset = offset;
    block.block_index = block_index;
    block.is_last_block = false;
    block.data = std::make_unique<char[]>(block_size_);

    ssize_t bytes_read = ::pread(fd, block.data.get(), block_size_, offset);

    if (bytes_read <= 0) {
      break; // EOF or ERROR
    }

    block.actual_size = bytes_read;
    block_queue.push(std::move(block));

    offset += block_size_;
    block_index++;

    if (block_index % 10 == 0) {
      std::cout << "\rhave read blocks: " << block_index
                << " queue size: " << block_queue.size() << std::flush;
    }

    if (block_index > 1000000) {
      std::cerr << "warning: may endless loop" << std::endl;
      break;
    }
  }
#else
  std::ifstream file(resolved_path, std::ios::binary);
  if (!file) {
    throw std::runtime_error("can not open file");
  }

  uint64_t offset = 0;
  size_t block_index = 0;

  while (file && !stop_reading) {
    while (block_queue.size() >= max_blocks_in_memory_ && !stop_reading) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (stop_reading)
      break;

    BlockData block;
    block.offset = offset;
    block.block_index = block_index;
    block.is_last_block = false;
    block.data = std::make_unique<char[]>(block_size_ + overlap_size_);

    file.read(block.data.get(), block_size_ + overlap_size_);
    block.actual_size = file.gcount();

    if (block.actual_size == 0) {
      break;
    }

    block_queue.push(std::move(block));
    offset += block_size_;
    block_index++;

    if (block_index % 10 == 0) {
      std::cout << "\rhave read blocks: " << block_index
                << " queue size: " << block_queue.size() << std::flush;
    }

    if (block_index > 1000000) {
      std::cerr << "warning: may endless loop" << std::endl;
      break;
    }
  }
#endif

  std::cout << std::endl;
}

} // namespace string_searcher