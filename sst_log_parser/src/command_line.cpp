#include "command_line.h"
#include "version.h"
#include <cstdlib>
#include <cstring>
#include <getopt.h>
#include <iostream>

// 短选项定义
const char *CommandLineParser::short_options_ = "hvcdi:o:t:C:";

// 长选项定义
const struct option CommandLineParser::long_options_[] = {
    {"help", no_argument, nullptr, 'h'},
    {"version", no_argument, nullptr, 'v'},
    {"check", no_argument, nullptr, 'c'},
    {"dump", no_argument, nullptr, 'd'},
    {"input", required_argument, nullptr, 'i'},
    {"output", required_argument, nullptr, 'o'},
    {"type", required_argument, nullptr, 't'},
    {"config", required_argument, nullptr, 'C'},
    {nullptr, 0, nullptr, 0}};

void CommandLineParser::PrintHelp(const char *program_name) {
  std::string str_program_name(program_name);
  str_program_name =
      str_program_name.substr(str_program_name.find_last_of('/') + 1);
  std::cout
      << "parse sst or log file, file must be specified.\n\n"
      << "Usage: " << str_program_name << " [OPTIONS]\n\n"
      << "Options:\n"
      << "  -h, --help                 Show this help message and exit\n"
      << "  -v, --version              Show version information\n"
      << "  -c, --check                Verify file(default: false)\n"
      << "  -d, --dump                 Dump file(default: false)\n"
      << "  -i, --input FILE           Input file, Path to SST, WAL or Manifest file\n"
      << "  -o, --output FILE          Output file(default: <file_name>_dump.txt)\n"
      << "  -t, --type VALUE           type value (sst, wal or manifest)\n"
      //<< "  -C, --config FILE          Configuration file\n"
      << "\nExamples:\n"
      << "  " << str_program_name << " -t sst -i 003794.sst -o output.txt -c\n"
      << "  " << str_program_name << " -t wal -i 000047.log -d\n"
      << std::endl;
}

void CommandLineParser::PrintVersion(const char *program_name) {
  std::string str_program_name(program_name);
  str_program_name = str_program_name.substr(str_program_name.find_last_of('/') + 1);
  std::cout << str_program_name 
            << " v" << APP_VERSION << " - " << BUILD_INFO << std::endl;
}

bool CommandLineParser::ValidateConfig(const ProgramConfig &config) {
  // 检查必要参数
  if (config.input_files.empty() && config.input_file.empty()) {
    std::cerr << "error: No input files specified" << std::endl;
    return false;
  }

  return true;
}

ProgramConfig CommandLineParser::Parse(int argc, char *argv[]) {
  ProgramConfig config;
  int option;
  int option_index = 0;

  // 重置 getopt
  optind = 1;

  while ((option = getopt_long(argc, argv, short_options_, long_options_,
                               &option_index)) != -1) {
    switch (option) {
    case 'h':
      config.help = true;
      break;

    case 'v':
      config.version = true;
      break;

    case 'c':
      config.check = true;
      break;

    case 'd':
      config.dump = true;
      break;

    case 'i': {
      config.input_file = optarg;
      break;
    }
    case 'o':
      config.output_file = optarg;
      break;

    case 't':
      config.file_type = optarg;
      break;

    case 'C':
      config.config_file = optarg;
      break;

    case 'p': {
      // 解析 key=value 参数
      std::string param(optarg);
      size_t pos = param.find('=');
      if (pos != std::string::npos) {
        std::string key = param.substr(0, pos);
        std::string value = param.substr(pos + 1);
        config.parameters[key] = value;
      } else {
        std::cout << "Warning: Invalid parameter format '" << param
                  << "', expected KEY=VALUE" << std::endl;
      }
      break;
    }

    case '?':
      // 未知选项，getopt 已经打印了错误信息
      throw std::runtime_error("Command line parsing failed");

    default:
      std::cout << "Unexpected option: " << static_cast<char>(option)
                << std::endl;
      throw std::runtime_error("Command line parsing failed");
    }
  }
  return config;
}

void CommandLineParser::PrintConfig(const ProgramConfig &config) {
  std::cout << "Configuration:\n"
            << "  Help: " << (config.help ? "yes" : "no") << "\n"
            << "  Version: " << (config.version ? "yes" : "no") << "\n"
            << "  Input files: ";

  if (config.input_files.empty()) {
    std::cout << "none";
  } else {
    for (size_t i = 0; i < config.input_files.size(); ++i) {
      if (i > 0)
        std::cout << ", ";
      std::cout << config.input_files[i];
    }
  }
  std::cout << "\n"
            << "  Output file: "
            << (config.output_file.empty() ? "none" : config.output_file)
            << "\n"
            << "  File type: " << config.file_type << "\n"
            << "  Config file: "
            << (config.config_file.empty() ? "none" : config.config_file)
            << "\n";

  std::cout << std::endl;
}