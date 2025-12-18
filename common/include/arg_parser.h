#ifndef ARG_PARSER_H
#define ARG_PARSER_H
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace arg_parser {

using Value = std::variant<std::monostate, std::string, int, double, bool>;

struct Option {
  std::string_view short_name;
  std::string_view long_name;
  std::string_view description;
  std::string_view value_name;
  Value default_value;
  bool required = false;
  std::function<void(const Value &)> validator;
};

class ArgParser {
public:
  ArgParser(std::string_view description = "");

  ArgParser &add_option(std::string_view short_name, std::string_view long_name,
                        std::string_view description,
                        std::string_view value_name = "",
                        Value default_value = {}, bool required = false,
                        std::function<void(const Value &)> validator = nullptr);

  void parse(int argc, char *argv[]);

  template <typename T>
  std::optional<T> get(std::string_view option_name) const {
    auto it = values_.find(option_name);
    if (it != values_.end()) {
      if (auto *value = std::get_if<T>(&it->second)) {
        return *value;
      }
    }
    return std::nullopt;
  }

  template <typename T>
  T get_or(std::string_view option_name, T default_value) const {
    if (auto value = get<T>(option_name)) {
      return *value;
    }
    return default_value;
  }

  bool has(std::string_view option_name) const;

  const std::vector<std::string_view> &positional() const;

  void print_help() const;

private:
  void handle_long_option(std::string_view arg, int &i, int argc, char *argv[]);

  void handle_short_option(std::string_view arg, int &i, int argc,
                           char *argv[]);

  void store_option(std::string_view long_name, std::string_view value_str);

  void store_option_by_short_name(std::string_view short_name,
                                  std::string_view value_str);

  Value parse_value(std::string_view value_str, const Option &opt);

  const Option *find_option_by_long_name(std::string_view long_name) const;

  const Option *find_option_by_short_name(std::string_view short_name) const;

  void validate_required_options();

  // 计算最大选项字符串长度
  void calc_max_option_length();

  void print_wrapped_description(const std::string &desc,
                                 const Value &default_value, bool required,
                                 int indent, int width) const;

private:
  std::vector<Option> options_;
  std::map<std::string, Value, std::less<>> values_;
  std::vector<std::string_view> positional_args_;
  std::string_view program_name_;
  std::string_view description_;
  int max_option_length_;
};
} // namespace arg_parser

#endif