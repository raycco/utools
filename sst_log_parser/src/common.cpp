#include "common.h"
#include <iomanip>
#include <sstream>

namespace sst_log_parser {
std::string ToHexString(const std::string &input) {
  std::stringstream ss;
  for (unsigned char c : input) {
    ss << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
       << static_cast<int>(c);
  }
  return ss.str();
}

std::string UrlEscape(const std::string &s) {
  std::string out;
  for (auto c : s) {
    if (std::isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~' ||
        c == '/') {
      out.push_back(c);
    } else {
      char t[4];
      snprintf(t, sizeof(t), "%%%02x", (int)(unsigned char)c);
      out.append(t);
    }
  }
  return out;
}

std::string UrlUnescape(const std::string &s) {
  std::string out;
  const char *end = s.c_str() + s.size();
  for (const char *c = s.c_str(); c < end; ++c) {
    switch (*c) {
    case '%': {
      unsigned char v = 0;
      for (unsigned i = 0; i < 2; ++i) {
        ++c;
        if (c >= end) {
          std::ostringstream ss;
          ss << "invalid escaped string at pos " << (c - s.c_str()) << " of '"
             << s << "'";
          throw std::runtime_error(ss.str());
        }
        v <<= 4;
        if (*c >= '0' && *c <= '9') {
          v += *c - '0';
        } else if (*c >= 'a' && *c <= 'f') {
          v += *c - 'a' + 10;
        } else if (*c >= 'A' && *c <= 'F') {
          v += *c - 'A' + 10;
        } else {
          std::ostringstream ss;
          ss << "invalid escaped string at pos " << (c - s.c_str()) << " of '"
             << s << "'";
          throw std::runtime_error(ss.str());
        }
      }
      out.push_back(v);
    } break;
    default:
      out.push_back(*c);
    }
  }
  return out;
}
} // namespace sst_log_parser