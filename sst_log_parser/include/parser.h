#ifndef PARSER_H
#define PARSER_H

#include <cstdint>
#include <fstream>
#include <string>

namespace sst_log_parser {

class Parser {
public:
  Parser(const std::string &in_filename, const std::string &out_filename,
         bool verify);
  virtual ~Parser();

  virtual void Dump() = 0;
  virtual bool Parse() = 0;

protected:
  bool OpenFile();

  bool ReadFile(int64_t offset, uint64_t size, std::string &output, bool is_begin = true);

protected:
  std::string in_filename_;
  std::string out_filename_;
  std::ifstream in_file_;
  std::ofstream out_file_;
  uint64_t file_size_;
  bool verify_;
};

} // namespace sst_log_parser
#endif