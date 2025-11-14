#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
#include <vector>

class FileManager {
public:
  static std::vector<std::string> FindFiles(const std::string &directory,
                                            const std::string &extension,
                                            bool recursive);
  static std::string RemoveExtension(const std::string &filename);
  static std::string ReplaceExtensionDot(const std::string &file_path);

private:
  static std::string ToLower(const std::string &str);
  static bool MatchExtension(const std::string &source_ext,
                             const std::string &target_ext);
};

#endif