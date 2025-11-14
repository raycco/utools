#include "file_str_searcher.h"
#include "utils.h"
#include <algorithm>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <stdexcept>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace file_str_searcher {

FileStrSearcher::FileStrSearcher(const std::string &device_path,
                                         bool case_sensitive)
    : device_path_(device_path), case_sensitive_(case_sensitive) {
    need_calc_offset_ = false;
    search_offset_ = 0;
    search_size_ = 0;
}

void FileStrSearcher::SetOffsetSize(uint64_t offset, uint64_t size) {
    need_calc_offset_ = false;
    search_offset_ = offset;
    search_size_ = size;
}

void FileStrSearcher::SetAllocSize(uint64_t alloc_size, double ratio, uint64_t min_size) {
    need_calc_offset_ = true;
    alloc_size_ = alloc_size;
    bluefs_ratio_ = ratio;
    bluefs_min_size_ = min_size;
}

void FileStrSearcher::CalcBluefsSpace() {
    uint64_t initial = device_size_ * bluefs_ratio_;
    initial = std::max(initial, bluefs_min_size_);
    // align to bluefs's alloc_size
    initial = p2roundup(initial, alloc_size_);
    // put bluefs in the middle of the device in case it is an HDD
    uint64_t start = p2align((device_size_ - initial) / 2, alloc_size_);
    //avoiding superblock overwrite
    start = std::max(alloc_size_, start);

    search_offset_ = start;
    search_size_ = initial;
}

std::string FileStrSearcher::GetActualPath(const std::string &origin_path) {
  std::string actual_path;
  struct stat st;
  if (lstat(origin_path.c_str(), &st) != 0) {
    std::cout << "lstat error: " << strerror(errno) << std::endl;
    return actual_path;
  }
  if (S_ISLNK(st.st_mode)) {

    std::vector<char> buffer(1024);
    ssize_t len = readlink(origin_path.c_str(), buffer.data(), buffer.size() - 1);
    if (len == -1) {
      return "";
    }
    buffer[len] = '\0';
    std::string target = std::string(buffer.data());
    if (!target.empty()) {
      // 如果是相对路径，转换为绝对路径
      if (target[0] != '/') { //todo
        std::string dir = origin_path.substr(0, origin_path.find_last_of('/'));
        actual_path = dir + "/" + target;
      } else {
        actual_path = target;
      }
      actual_path = GetActualPath(actual_path);
    }
  } else if (S_ISDIR(st.st_mode)) {

  } else {
    actual_path = origin_path;
  }
  return actual_path;
}

std::vector<uint64_t> FileStrSearcher::Search(const std::string &pattern) {
  std::vector<uint64_t> positions;

  std::string actual_path = GetActualPath(device_path_);
  if (actual_path.empty()) {
    throw std::runtime_error("path may not exist: " + device_path_);
  }

  std::cout << "actual path: " << actual_path << std::endl;

  // Linux/Unix implementation
  int fd = open(actual_path.c_str(), O_RDONLY);
  if (fd == -1) {
    throw std::runtime_error("can not open device: " + device_path_);
  }

  struct stat st;
  if (fstat(fd, &st) != 0) {
    close(fd);
    throw std::runtime_error("fstat device error");
  }

  device_size_ = st.st_size;
  if (need_calc_offset_) {
    CalcBluefsSpace();
  } else {
    if (search_size_ <= 0) {
        search_size_ = device_size_;
    }
  }
  if (lseek(fd, search_offset_, SEEK_SET) == -1) {
    close(fd);
    throw std::runtime_error("can not seek to offset: " + std::to_string(search_offset_));
  }

  std::cout << "search offset: " << search_offset_ << " search size: " << search_size_ << std::endl;

  char *buffer = new char[kBufferSize];
  std::string search_pattern = case_sensitive_ ? pattern : ToLower(pattern);
  size_t total_read = 0;

  while (total_read < search_size_) {
    size_t bytes_to_read = kBufferSize;
    if (total_read + bytes_to_read > search_size_) {
      bytes_to_read = search_size_ - total_read;
    }

    ssize_t bytes_read = read(fd, buffer, bytes_to_read);
    if (bytes_read == -1) {
      delete[] buffer;
      close(fd);
      throw std::runtime_error("read error");
    }

    if (bytes_read == 0)
      break;

    SearchInBuffer(buffer, bytes_read, search_pattern, total_read, positions);
    total_read += bytes_read - search_pattern.size() + 1;
    lseek(fd, search_offset_ + total_read, SEEK_SET);

    if (total_read % (10 * kBufferSize) == 0) {
      double progress = (double)total_read / search_size_ * 100;
      std::cout << "\rsearch progress: " << std::fixed << std::setprecision(1)
                << progress << "%" << std::flush;
    }

    if (total_read + search_pattern.size() > search_size_) {
        break;
    }
  }

  delete[] buffer;
  close(fd);

  std::cout << "\rsearch " << positions.size() << " matches." << std::endl;
  return positions;
}

void FileStrSearcher::SearchAndDisplay(const std::string &pattern, int context_bytes) {
  std::cout << "search: \"" << string2hex(pattern) << "\"" << " in device: " << device_path_ << std::endl;

  auto positions = Search(pattern);

  if (positions.empty()) {
    std::cout << "not found" << std::endl;
    return;
  }

  std::cout << "\nsearch " << positions.size() << " matches:" << std::endl;
  std::cout << "==========================================" << std::endl;

  int fd = open(device_path_.c_str(), O_RDONLY);
  if (fd == -1) {
    throw std::runtime_error("can not open device: " + device_path_);
  }

  for (uint64_t pos : positions) {
    DisplayContext(fd, pos, pattern.length(), context_bytes);
  }

  close(fd);
}

void FileStrSearcher::SearchInBuffer(const char *buffer, uint64_t buffer_size,
                                         const std::string &pattern,
                                         uint64_t base_offset,
                                         std::vector<uint64_t> &positions) {
  if (pattern.empty() || buffer_size < pattern.length())
    return;

  for (uint64_t i = 0; i <= buffer_size - pattern.length(); ++i) {
    bool match = true;

    if (case_sensitive_) {
      match = (memcmp(buffer + i, pattern.c_str(), pattern.length()) == 0);
    } else {
      for (uint64_t j = 0; j < pattern.length(); ++j) {
        if (ToLower(static_cast<char>(buffer[i + j])) != pattern[j]) {
          match = false;
          break;
        }
      }
    }

    if (match) {
      positions.push_back(base_offset + i);
    }
  }
}

void FileStrSearcher::DisplayContext(int fd, uint64_t position,
                                         uint64_t pattern_length,
                                         int context_bytes) {
  off_t offset = (position > context_bytes) ? position - context_bytes : 0;

  if (lseek(fd, offset, SEEK_SET) != -1) {
    uint64_t read_size = pattern_length + 2 * context_bytes;
    unsigned char *context_buffer = new unsigned char[read_size];
    uint64_t bytes_read = read(fd, context_buffer, read_size);

    if (bytes_read > 0) {
      std::cout << "offset: 0x" << std::hex << position << std::dec << " ("
                << position << ")" << std::endl;

      for (uint64_t i = 0; i < bytes_read; ++i) {
        unsigned char c = context_buffer[i];
        if (i % context_bytes == 0) {
            std::cout << "\n" << std::hex << std::setw(8) << std::setfill('0') << offset + i << " ";
        }
        std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c) << " ";
      }
      std::cout << "\n------------------------------------------" << std::endl;
    }

    delete[] context_buffer;
  }
}

std::string FileStrSearcher::ToLower(const std::string &str) {
  std::string result = str;
  std::transform(result.begin(), result.end(), result.begin(), ::tolower);
  return result;
}

char FileStrSearcher::ToLower(char c) {
  return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}
} // namespace file_str_searcher