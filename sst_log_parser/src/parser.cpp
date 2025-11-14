#include "parser.h"
#include "file_manager.h"
#include <iostream>

namespace sst_log_parser {

Parser::Parser(const std::string &in_filename, const std::string &out_filename,
               bool verify)
    : in_filename_(in_filename), out_filename_(out_filename), verify_(verify) {

  OpenFile();
}

Parser::~Parser() {
  if (in_file_.is_open()) {
    in_file_.close();
  }

  if (out_file_.is_open()) {
    out_file_.close();
  }
}

bool Parser::OpenFile() {
  in_file_.open(in_filename_, std::ios::binary);
  if (!in_file_.is_open()) {
    std::cout << "failed to open file: " << in_filename_ << std::endl;
    return false;
  }

  // 获取文件大小
  in_file_.seekg(0, std::ios::end);
  file_size_ = in_file_.tellg();
  in_file_.seekg(0, std::ios::beg);

  std::cout << "file size: " << file_size_ << " bytes" << std::endl;

  if (out_filename_.empty()) {
    std::string out_filename = FileManager::ReplaceExtensionDot(in_filename_);
    out_filename_ = out_filename + "_dump.txt";
  }

  out_file_.open(out_filename_,
                 std::ios::binary | std::ios::out | std::ios::trunc);
  out_file_.close();

  out_file_.open(out_filename_, std::ios::binary | std::ios::app);
  if (!out_file_.is_open()) {
    std::cout << "failed to open file: " << out_filename_ << std::endl;
    return false;
  }

  return true;
}

bool Parser::ReadFile(int64_t offset, uint64_t size, std::string &output,
                      bool is_begin) {
  if (is_begin) {
    in_file_.seekg(offset, std::ios::beg);
  } else {
    in_file_.seekg(offset, std::ios::end);
  }

  output.clear();
  output.resize(size);
  in_file_.read(&output[0], size);
  return true;
}

} // namespace sst_log_parser