#pragma once

#include <rocksdb/db.h>
#include <rocksdb/options.h>
#include <rocksdb/slice.h>
#include <rocksdb/status.h>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>

class RocksDBWrapper {
public:
    // 数据库打开模式
    enum OpenMode {
        ReadWrite,
        ReadOnly,
        CreateIfMissing
    };

    // 批量操作结果
    struct BatchResult {
        bool success;
        std::string error_msg;
        size_t operations_count;
    };

    // 迭代器回调函数类型
    using IterateCallback = std::function<bool(const std::string& key, const std::string& value)>;

    // 构造和析构
    RocksDBWrapper();
    ~RocksDBWrapper();

    // 禁止拷贝
    RocksDBWrapper(const RocksDBWrapper&) = delete;
    RocksDBWrapper& operator=(const RocksDBWrapper&) = delete;

    // 移动构造和赋值
    RocksDBWrapper(RocksDBWrapper&& other) noexcept;
    RocksDBWrapper& operator=(RocksDBWrapper&& other) noexcept;

    // 数据库操作
    bool Open(const std::string& db_path, OpenMode mode = CreateIfMissing);
    void Close();
    bool IsOpen() const;

    // 基本的 KV 操作
    bool Put(const std::string& key, const std::string& value);
    bool Get(const std::string& key, std::string& value);
    bool Delete(const std::string& key);
    bool DeleteRange(const std::string &begin_key, const std::string &end_key);
    bool Exists(const std::string& key);

    // 批量操作
    BatchResult PutBatch(const std::unordered_map<std::string, std::string>& kvs);
    BatchResult DeleteBatch(const std::vector<std::string>& keys);

    // 范围查询和迭代
    bool GetRange(const std::string& start_key, const std::string& end_key, 
                  std::vector<std::pair<std::string, std::string>>& results);
    void Iterate(const IterateCallback& callback);
    void IteratePrefix(const std::string& prefix, const IterateCallback& callback);

    // 数据库管理
    bool CompactRange();
    bool Backup(const std::string& backup_path);
    bool Restore(const std::string& backup_path, const std::string& db_path);

    // 统计信息
    std::string GetStats();
    uint64_t GetApproximateSize();
    size_t GetKeyCount();

    // 错误处理
    std::string GetLastError() const;
    void ClearError();

private:
    rocksdb::DB *db_ = nullptr;
    rocksdb::Options options_;
    rocksdb::ReadOptions read_options_;
    rocksdb::WriteOptions write_options_;
    mutable std::string last_error_;
    std::string db_path_;

    // 初始化配置
    void InitializeOptions();
    
    // 错误处理
    void SetError(const std::string& error_msg);
    void SetErrorFromStatus(const rocksdb::Status& status);
    
    // 检查数据库状态
    bool CheckDBOpen() const;
};