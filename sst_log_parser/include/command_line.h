#ifndef COMMAND_LINE_H
#define COMMAND_LINE_H

#include <map>
#include <string>
#include <vector>

const std::string kFileTypeSST = "sst";
const std::string kFileTypeWAL = "wal";
const std::string kFileTypeManifest = "manifest";

struct ProgramConfig {
  bool help = false;
  bool version = false;
  bool check = false;
  bool dump = false;

  std::string input_file;
  std::string input_file_path;
  std::string output_file;
  std::string config_file;

  std::string file_type;

  std::vector<std::string> input_files;
  std::vector<std::string> extra_args;

  std::map<std::string, std::string> parameters;
};

class CommandLineParser {
public:
  static const char *short_options_;
  static const struct option long_options_[];

  static void PrintHelp(const char *program_name);
  static void PrintVersion(const char *program_name);
  static bool ValidateConfig(const ProgramConfig &config);
  static ProgramConfig Parse(int argc, char *argv[]);
  static void PrintConfig(const ProgramConfig &config);
};

#endif