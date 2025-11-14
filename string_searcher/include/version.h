#ifndef VERSION_H
#define VERSION_H

#include <string_view>

#define APP_VERSION "1.0.0"

constexpr auto operator""_build(const char* str, size_t) {
    return std::string_view(str);
}
constexpr auto BUILD_INFO = "Compiled on " __DATE__ " at " __TIME__ ""_build;

#endif