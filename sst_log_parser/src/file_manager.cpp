#include "file_manager.h"
#include <algorithm>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

std::vector<std::string> FileManager::FindFiles(const std::string &directory,
                                                const std::string &extension,
                                                bool recursive) {
  std::vector<std::string> files;
  try {
    if (!fs::exists(directory)) {
      std::cout << "file or dir not exist: " << directory << std::endl;
      return files;
    }

    if (!fs::is_directory(directory)) {
      return files;
    }

    if (recursive) {
      for (const auto &entry : fs::recursive_directory_iterator(directory)) {
        if (entry.is_regular_file()) {
          if (MatchExtension(entry.path().extension().string(), extension)) {
            files.push_back(entry.path().string());
          }
        }
      }
    } else {
      for (const auto &entry : fs::directory_iterator(directory)) {
        if (entry.is_regular_file()) {
          if (MatchExtension(entry.path().extension().string(), extension)) {
            files.push_back(entry.path().string());
          }
        }
      }
    }

    // 按文件名排序
    std::sort(files.begin(), files.end());

  } catch (const fs::filesystem_error &e) {
    std::cout << "list dir error: " << e.what() << std::endl;
  }

  return files;
}

std::string FileManager::RemoveExtension(const std::string &filename) {
  fs::path filePath(filename);
  return filePath.replace_extension("").string();
}

std::string FileManager::ReplaceExtensionDot(const std::string &file_path) {
  fs::path path_obj(file_path);

  // 获取文件名（不含路径）
  std::string filename = path_obj.filename().string();

  // 查找最后一个点号
  size_t dot_pos = filename.find_last_of('.');

  if (dot_pos != std::string::npos && dot_pos != 0) { // 有点号且不是隐藏文件
    // 将点号替换为下划线
    filename[dot_pos] = '_';
  }
  // 重建完整路径
  return (path_obj.parent_path() / filename).string();
}

std::string FileManager::ToLower(const std::string &str) {
  std::string result = str;
  std::transform(result.begin(), result.end(), result.begin(), ::tolower);
  return result;
}

bool FileManager::MatchExtension(const std::string &source_ext,
                                 const std::string &target_ext) {

  std::string source_ext_lower = ToLower(source_ext);
  std::string target_ext_lower = ToLower(target_ext);
  if (!target_ext_lower.empty() && target_ext_lower[0] != '.') {
    target_ext_lower = "." + target_ext_lower;
  }
  if (source_ext_lower == target_ext_lower) {
    return true;
  }
  return false;
}