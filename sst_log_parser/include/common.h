#ifndef COMMON_H
#define COMMON_H

#include <string>

namespace sst_log_parser {

std::string ToHexString(const std::string &input);

std::string UrlEscape(const std::string &s);

std::string UrlUnescape(const std::string &s);

} // namespace sst_log_parser
#endif