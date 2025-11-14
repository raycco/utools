#include "common.h"
#include "string_searcher.h"
#include "utils.h"
#include "version.h"
#include <cstdlib>
#include <iostream>
#include <string>

using namespace string_searcher;

void show_help(const char *program_name) {
  std::string str_program_name(program_name);
  str_program_name = str_program_name.substr(str_program_name.find_last_of('/') + 1);
  std::cout << "string search in regular or block file (C++17)" << std::endl;
  std::cout << "usage: " << str_program_name << " <file_path> <pattern> [options]" << std::endl;
  std::cout << std::endl;
  std::cout << "options:" << std::endl;
  std::cout << "  -i, --ignore-case             case sensitive (take effect when text string)" << std::endl;
  std::cout << "  -d, --display-progress        display search progress(default: false)" << std::endl;
  std::cout << "  -b, --block-size N            the block size for read (default: 4MB)" << std::endl;
  std::cout << "  -n, --num-threads N           the number of thread for search(default: CPU core)" << std::endl;
  std::cout << "  -p, --pattern-type N          the type of pattern string (default: 0)" << std::endl;
  std::cout << "                                0: byte string (Little-Endian)" << std::endl;
  std::cout << "                                1: text string" << std::endl;
  std::cout << "  -t, --search-type N           the search type (default: 0)" << std::endl;
  std::cout << "                                0: search in entire file" << std::endl;
  std::cout << "                                1: search in bluefs inital space" << std::endl;
  std::cout << "                                2: search by offset and size" << std::endl;
  std::cout << "  -o, --offset OFFSET           the start offset for search (default: 0)" << std::endl;
  std::cout << "  -s, --size SIZE               the size for search (default: 0)" << std::endl;
  std::cout << "  -r, --bluefs-ratio RATIO      the ratio for bluefs (default: 0.04)" << std::endl;
  std::cout << "  -m, --bluefs-min-size SIZE    the min size for bluefs (default: 1G)" << std::endl;
  std::cout << "  -a, --bluefs-alloc-size SIZE  the alloc size for bluefs (default: 64K)" << std::endl;
  std::cout << "  -v, --version                 show version" << std::endl;
  std::cout << "  -h, --help                    show help information" << std::endl;
  std::cout << std::endl;
  std::cout << "example:" << std::endl;
  std::cout << "  " << str_program_name << " /dev/sda \"37e04c55\"" << std::endl;
  std::cout << "  " << str_program_name << " 003794.sst \"37e04c55\" -o 0xf3b1ef"  << std::endl;
  std::cout << "  " << str_program_name << " large_file.bin \"secret\" -i -p 1 -b 8M --offset 15970799" << std::endl;
  std::cout << "  " << str_program_name << " /var/lib/ceph/${fsid}/block \"key\" -p 1 -n 8 -t 1" << std::endl;
}

void show_version(const char *program_name) {
  std::string str_program_name(program_name);
  str_program_name = str_program_name.substr(str_program_name.find_last_of('/') + 1);
  std::cout << str_program_name << " v" << APP_VERSION <<" - " <<  BUILD_INFO << std::endl;
}

void parser_args(int argc, char **argv, Config &config) {
  if (argc < 2) {
    config.show_help = true;
    return;
  }

  if (argc < 3 && argc > 1) {
    std::string arg = argv[1];
    if (arg == "-v" || arg == "--version") {
      config.show_version = true;
    } else {
      config.show_help = true;
    }
    return;
  }
  
  config.file_path = argv[1];
  config.search_pattern = argv[2];
  uint64_t search_offset = 0;
  uint64_t search_size = 0;
  double ratio = bluefs_ratio_default;
  uint64_t min_size = bluefs_min_size_default;
  uint64_t alloc_size = bluefs_alloc_size_default;

  // 解析参数
  for (int i = 3; i < argc; ++i) {
    std::string arg = argv[i];

    if (arg == "-i" || arg == "--ignore-case") {
      config.case_sensitive = false;
    } else if (arg == "-d" || arg == "--display-progress") {
      config.search_param.display_progress = true;
    }else if (arg == "-b" || arg == "--block-size") {
      if (++i < argc) {
        config.block_size = parse_size(argv[i]);
      }
    } else if (arg == "-o" || arg == "--offset") {
      if (++i < argc) {
        search_offset = parse_offset(argv[i]);
      }
    } else if (arg == "-s" || arg == "--size") {
      if (++i < argc) {
        search_size = parse_size(argv[i]);
      }
    } else if (arg == "-n" || arg == "--num-threads") {
      if (++i < argc) {
        config.num_threads = std::stoul(argv[i]);
      }
    } else if (arg == "-p" || arg == "--pattern-type") {
      if (++i < argc) {
        config.search_param.pattern_type = (PatternType)std::stoi(argv[i]);
      }
    } else if (arg == "-t" || arg == "--search-type") {
      if (++i < argc) {
        config.search_param.search_type = (SearchType)std::stoi(argv[i]);
      }
    } else if (arg == "-r" || arg == "--blufs-ratio") {
      if (++i < argc) {
        ratio = std::stod(argv[i]);
      }
    } else if (arg == "-m" || arg == "--bluefs-min-size") {
      if (++i < argc) {
        min_size = parse_size(argv[i]);
      }
    } else if (arg == "-a" || arg == "--bluefs-alloc-size") {
      if (++i < argc) {
        alloc_size = parse_size(argv[i]);
      }
    } else if (arg == "-v" || arg == "--version") {
      config.show_version = true;
    } else if (arg == "-h" || arg == "--help") {
      config.show_help = true;
    } else {
      throw std::invalid_argument("unknown option: " + arg);
    }
  }

  if (config.search_param.pattern_type == BYTE_STR) {
    if (!ishexstring(config.search_pattern)) {
      throw std::invalid_argument("search pattern has non hex character");
      return;
    }
    config.search_pattern = hex2string(config.search_pattern);
    config.case_sensitive = false;
  }

  config.max_blocks = config.num_threads * 2 - 1;

  if(search_offset > 0) {
    config.search_param.search_type = SearchType::SEARCH_BY_OFFSET;
  }

  if (config.search_param.search_type == SearchType::SEARCH_BY_OFFSET) {
    config.search_param.offset_param.offset = search_offset;
    config.search_param.offset_param.size = search_size;
  } else if (config.search_param.search_type == SearchType::SEARCH_IN_BLUEFS) {
    config.search_param.bluefs_param.bluefs_ratio = ratio;
    config.search_param.bluefs_param.bluefs_min_size = min_size;
    config.search_param.bluefs_param.alloc_size = alloc_size;
  } else {
    config.search_param.search_type = SearchType::SEARCH_IN_ENTIRE_FILE;
  }
}

int main(int argc, char **argv) {
  try {
    Config config;
    parser_args(argc, argv, config);
    if (config.show_help) {
      show_help(argv[0]);
      return EXIT_SUCCESS;
    } 

    if (config.show_version) {
      show_version(argv[0]);
      return EXIT_SUCCESS;
    }

    if (config.search_pattern.empty()) {
      return EXIT_FAILURE;
    }

    StringSearcher searcher(config.file_path, config.case_sensitive,
                          config.block_size, config.num_threads,
                          config.max_blocks);
    searcher.search(config.search_pattern, config.search_param);

  } catch (const std::exception &e) {
    std::cerr << "error: " << e.what() << std::endl;
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}