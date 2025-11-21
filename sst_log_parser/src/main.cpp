#include "command_line.h"
#include "manifest_parser.h"
#include "sst_parser.h"
#include "wal_parser.h"
#include <cstdlib>
#include <string>
#include <unistd.h>

using namespace std;
using namespace sst_log_parser;

int main(int argc, char **argv) {
  ProgramConfig config = CommandLineParser::Parse(argc, argv);
  if (config.help) {
    CommandLineParser::PrintHelp(argv[0]);
    return EXIT_SUCCESS;
  }

  if (config.version) {
    CommandLineParser::PrintVersion(argv[0]);
    return EXIT_SUCCESS;
  }

  if (config.input_file.empty()) {
    CommandLineParser::PrintHelp(argv[0]);
    return EXIT_FAILURE;
  }

  Parser *parser = nullptr;
  if (config.file_type == kFileTypeSST) {
    parser = new sst::SSTParser(config.input_file, config.output_file, config.check);
  } else if (config.file_type == kFileTypeWAL) {
    parser = new log::wal::WALParser(config.input_file, config.output_file, config.check);
  } else if (config.file_type == kFileTypeManifest) {
    parser = new log::manifest::ManifestParser(config.input_file, config.output_file, config.check);
  } else {
    CommandLineParser::PrintHelp(argv[0]);
    return EXIT_SUCCESS;
  }

  if (config.dump) {
    parser->Dump();
  } else {
    parser->Parse();
  }

  if (parser != nullptr) {
    delete parser;
  }

  return EXIT_SUCCESS;
}