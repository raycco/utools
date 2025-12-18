#include "arg_parser.h"
#include <iomanip>
#include <iostream>

namespace arg_parser {

ArgParser::ArgParser(std::string_view description)
    : description_(description) {}

ArgParser &ArgParser::add_option(std::string_view short_name,
                                 std::string_view long_name,
                                 std::string_view description,
                                 std::string_view value_name,
                                 Value default_value, bool required,
                                 std::function<void(const Value &)> validator) {
  options_.push_back({short_name, long_name, description, value_name,
                      default_value, required, validator});
  calc_max_option_length();
  return *this;
}

void ArgParser::parse(int argc, char *argv[]) {
  program_name_ = argv[0];
  program_name_ = program_name_.substr(program_name_.find_last_of('/') + 1);

  // 设置默认值
  for (const auto &opt : options_) {
    if (!std::holds_alternative<std::monostate>(opt.default_value)) {
      values_[std::string(opt.long_name)] = opt.default_value;
    }
  }

  for (int i = 1; i < argc; ++i) {
    std::string_view arg = argv[i];

    if (arg == "--help" || arg == "-h") {
      print_help();
      std::exit(0);
    }

    if (arg.size() > 2 && arg.substr(0, 2) == "--") {
      handle_long_option(arg, i, argc, argv);
    } else if (arg.size() > 1 && arg.substr(0, 1) == "-") {
      handle_short_option(arg, i, argc, argv);
    } else {
      positional_args_.push_back(arg);
    }
  }

  validate_required_options();
}

bool ArgParser::has(std::string_view option_name) const {
  return values_.find(option_name) != values_.end();
}

const std::vector<std::string_view> &ArgParser::positional() const {
  return positional_args_;
}

void ArgParser::print_help() const {

  std::cout << description_ << "\n\n";
  std::cout << "usage: " << program_name_ << " [option]";
  if (!positional_args_.empty()) {
    std::cout << " [param...]";
  }
  std::cout << "\n\n[options]:\n";

  // 设置输出格式
  const int column_width = max_option_length_ + 2;       // 选项列宽度
  const int total_width = 80;                            // 总宽度
  const int desc_width = total_width - column_width - 2; // 描述列宽度

  for (const auto &opt : options_) {
    // 构建选项字符串
    std::string option_str = "  ";
    if (!opt.short_name.empty()) {
      option_str += "-" + std::string(opt.short_name);
      if (!opt.long_name.empty()) {
        option_str += ", ";
      }
    }
    if (!opt.long_name.empty()) {
      option_str += "--" + std::string(opt.long_name);
    }

    if (!opt.value_name.empty()) {
      option_str += " " + std::string(opt.value_name);
    }

    // 输出选项（左对齐，固定宽度）
    std::cout << std::left << std::setw(column_width) << option_str;

    // 输出描述，自动换行并保持对齐
    print_wrapped_description(std::string(opt.description), opt.default_value,
                              opt.required, column_width, desc_width);
  }
}

void ArgParser::handle_long_option(std::string_view arg, int &i, int argc,
                                   char *argv[]) {
  auto equal_pos = arg.find('=');
  std::string_view key, value_str;

  if (equal_pos != std::string_view::npos) {
    key = arg.substr(2, equal_pos - 2);
    value_str = arg.substr(equal_pos + 1);
  } else {
    key = arg.substr(2);
    if (i + 1 < argc && argv[i + 1][0] != '-') {
      value_str = argv[++i];
    }
  }

  if (!key.empty()) {
    store_option(key, value_str);
  }
}

void ArgParser::handle_short_option(std::string_view arg, int &i, int argc,
                                    char *argv[]) {
  auto key = arg.substr(1);
  if (key.length() == 1) {
    std::string_view value_str;
    if (i + 1 < argc && argv[i + 1][0] != '-') {
      value_str = argv[++i];
    }
    store_option_by_short_name(key, value_str);
  }
}

void ArgParser::store_option(std::string_view long_name,
                             std::string_view value_str) {
  auto opt = find_option_by_long_name(long_name);
  if (!opt) {
    throw std::runtime_error("unknown option: --" + std::string(long_name));
  }

  Value value = parse_value(value_str, *opt);
  if (opt->validator) {
    opt->validator(value);
  }

  values_[std::string(opt->long_name)] = value;
}

void ArgParser::store_option_by_short_name(std::string_view short_name,
                                           std::string_view value_str) {
  auto opt = find_option_by_short_name(short_name);
  if (!opt) {
    throw std::runtime_error("unknown option: -" + std::string(short_name));
  }

  Value value = parse_value(value_str, *opt);
  if (opt->validator) {
    opt->validator(value);
  }

  values_[std::string(opt->long_name)] = value;
}

Value ArgParser::parse_value(std::string_view value_str, const Option &opt) {
  if (value_str.empty()) {
    return true; // 标志选项
  }

  // 根据默认值类型推断
  if (!std::holds_alternative<std::monostate>(opt.default_value)) {
    if (std::holds_alternative<int>(opt.default_value)) {
      return std::stoi(std::string(value_str));
    } else if (std::holds_alternative<double>(opt.default_value)) {
      return std::stod(std::string(value_str));
    } else if (std::holds_alternative<bool>(opt.default_value)) {
      return value_str == "true" || value_str == "1" || value_str == "yes";
    }
  }

  return std::string(value_str);
}

const Option *
ArgParser::find_option_by_long_name(std::string_view long_name) const {
  for (const auto &opt : options_) {
    if (opt.long_name == long_name) {
      return &opt;
    }
  }
  return nullptr;
}

const Option *
ArgParser::find_option_by_short_name(std::string_view short_name) const {
  for (const auto &opt : options_) {
    if (opt.short_name == short_name) {
      return &opt;
    }
  }
  return nullptr;
}

void ArgParser::validate_required_options() {
  for (const auto &opt : options_) {
    if (opt.required && !has(opt.long_name)) {
      throw std::runtime_error("required option --" + std::string(opt.long_name) + " not provide");
    }
  }
}

void ArgParser::calc_max_option_length() {
  max_option_length_ = 0;
  for (const auto &opt : options_) {
    int length = 0;
    if (!opt.short_name.empty()) {
      length += 2; // "-x"
      if (!opt.long_name.empty()) {
        length += 2; // ", "
      }
    }
    if (!opt.long_name.empty()) {
      length += 2 + opt.long_name.length(); // "--long"
    }

    if (!opt.value_name.empty()) {
      length += 2 + opt.long_name.length();
    }
    max_option_length_ = std::max(max_option_length_, length);
  }
}

void ArgParser::print_wrapped_description(const std::string &desc,
                                          const Value &default_value,
                                          bool required, int indent,
                                          int width) const {
  std::string full_desc = desc;

  // 添加默认值信息
  if (!std::holds_alternative<std::monostate>(default_value)) {
    std::stringstream ss;
    if (std::holds_alternative<std::string>(default_value)) {
      std::string value_str = std::get<std::string>(default_value);
      if (!value_str.empty()) {
        full_desc += " (default: \"" + value_str + "\")";
      }
    } else if (std::holds_alternative<double>(default_value)) {
      double value_duble = std::get<double>(default_value);
      full_desc += " (default: \"" + std::to_string(value_duble) + "\")";
    } else if (std::holds_alternative<int>(default_value)) {
      int value_int = std::get<int>(default_value);
      full_desc += " (default: \"" + std::to_string(value_int) + "\")";
    } else if (std::holds_alternative<bool>(default_value)) {
      bool value_bool = std::get<bool>(default_value);
      full_desc += " (default: \"" + std::to_string(value_bool) + "\")";
    }
  }

  // 添加必填信息
  if (required) {
    full_desc += " [REQUIRED]";
  }

  // 分词和换行
  std::istringstream words(full_desc);
  std::string word;
  int current_length = 0;

  // 输出第一行
  bool first_line = true;
  while (words >> word) {
    if (current_length + word.length() + (current_length > 0 ? 1 : 0) > width) {
      std::cout << "\n" << std::setw(indent) << "";
      current_length = 0;
      first_line = false;
    }

    if (current_length > 0) {
      std::cout << " ";
      current_length++;
    }

    std::cout << word;
    current_length += word.length();
  }

  std::cout << "\n";
}
} // namespace arg_parser