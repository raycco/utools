#include "arg_parser.h"
#include <iostream>

using namespace arg_parser;

int main(int argc, char *argv[]) {
  ArgParser parser("arg parser demo");

  parser.add_option("h", "help", "show help information")
      .add_option("v", "version", "show version")
      .add_option("i", "input", "input file", "FILE", std::string("input.txt"), true)
      .add_option("n", "number", "number parameter", "NUM", 42)
      .add_option("s", "size", "size parameter", "SIZE", 1.0)
      .add_option("f", "flag", "flag parameter", "", false);

  try {
    parser.parse(argc, argv);

    if (parser.get<bool>("version").value_or(false)) {
      std::cout << "v3.0.0" << std::endl;
      return 0;
    }

    auto input_file = parser.get<std::string>("input").value_or("default.txt");
    auto number = parser.get<int>("number").value_or(0);
    auto size = parser.get<double>("size").value_or(1.0);
    auto flag = parser.get<bool>("flag").value_or(false);

    std::cout << "input file: " << input_file << std::endl;
    std::cout << "number: " << number << std::endl;
    std::cout << "size: " << size << std::endl;
    std::cout << "flag: " << std::boolalpha << flag << std::endl;

    for (auto pos : parser.positional()) {
      std::cout << "position parameter: " << pos << std::endl;
    }

  } catch (const std::exception &e) {
    std::cerr << "error: " << e.what() << std::endl;
    parser.print_help();
    return 1;
  }

  return 0;
}