#include "rocksdb_wrapper.h"
#include <rocksdb/utilities/backupable_db.h>
#include <rocksdb/utilities/checkpoint.h>
#include <rocksdb/table.h>
#include <rocksdb/filter_policy.h>
#include <iostream>

RocksDBWrapper::RocksDBWrapper() {
    InitializeOptions();
}

RocksDBWrapper::~RocksDBWrapper() {
    Close();
}

RocksDBWrapper::RocksDBWrapper(RocksDBWrapper&& other) noexcept 
    : db_(std::move(other.db_)),
      options_(std::move(other.options_)),
      read_options_(std::move(other.read_options_)),
      write_options_(std::move(other.write_options_)),
      last_error_(std::move(other.last_error_)),
      db_path_(std::move(other.db_path_)) {
}

RocksDBWrapper& RocksDBWrapper::operator=(RocksDBWrapper&& other) noexcept {
    if (this != &other) {
        Close();
        db_ = std::move(other.db_);
        options_ = std::move(other.options_);
        read_options_ = std::move(other.read_options_);
        write_options_ = std::move(other.write_options_);
        last_error_ = std::move(other.last_error_);
        db_path_ = std::move(other.db_path_);
    }
    return *this;
}

void RocksDBWrapper::InitializeOptions() {
    // 优化数据库选项
    options_.create_if_missing = true;
    options_.create_missing_column_families = true;
    
    // 性能优化选项
    options_.IncreaseParallelism();
    options_.OptimizeLevelStyleCompaction();
    options_.max_open_files = 1000;
    options_.max_background_compactions = 4;
    options_.max_background_flushes = 2;
    
    // 写选项优化
    write_options_.sync = false;
    write_options_.disableWAL = false;
    
    // 读选项优化
    read_options_.verify_checksums = true;
    read_options_.fill_cache = true;
    
    // 表选项
    rocksdb::BlockBasedTableOptions table_options;
    table_options.block_size = 4 * 1024;
    table_options.cache_index_and_filter_blocks = true;
    table_options.pin_l0_filter_and_index_blocks_in_cache = true;
    table_options.filter_policy.reset(rocksdb::NewBloomFilterPolicy(10, false));
    options_.table_factory.reset(rocksdb::NewBlockBasedTableFactory(table_options));

    /*
    options_.create_if_missing = true;
    options_.compression = rocksdb::kNoCompression; //rocksdb::kSnappyCompression;
    //options_.target_file_size_base
    //options_.max_bytes_for_level_base
    //options_.compression_opts.enabled = true;
    //options_.compression_opts.max_dict_bytes = 4096;
    //options_.compression_opts.zstd_max_train_bytes = 0;
    rocksdb::BlockBasedTableOptions bbto;
    //bbto.index_type = rocksdb::BlockBasedTableOptions::IndexType::kTwoLevelIndexSearch;
    //bbto.partition_filters = true;
    bbto.filter_policy.reset(rocksdb::NewBloomFilterPolicy(10));
    options_.table_factory.reset(rocksdb::NewBlockBasedTableFactory(bbto));*/
}

bool RocksDBWrapper::Open(const std::string& db_path, OpenMode mode) {
    Close();
    
    rocksdb::Status status;
    
    switch (mode) {
        case ReadWrite:
            options_.create_if_missing = false;
            status = rocksdb::DB::Open(options_, db_path, &db_);
            break;
        case ReadOnly:
            status = rocksdb::DB::OpenForReadOnly(options_, db_path, &db_);
            break;
        case CreateIfMissing:
            options_.create_if_missing = true;
            status = rocksdb::DB::Open(options_, db_path, &db_);
            break;
    }
    
    if (status.ok()) {
        db_path_ = db_path;
        return true;
    } else {
        SetErrorFromStatus(status);
        return false;
    }
}

void RocksDBWrapper::Close() {
    if (db_) {
        db_->Close();
        delete db_;
        db_ = nullptr;
        db_path_.clear();
    }
}

bool RocksDBWrapper::IsOpen() const {
    return db_ != nullptr;
}

bool RocksDBWrapper::Put(const std::string& key, const std::string& value) {
    if (!CheckDBOpen()) return false;
    
    rocksdb::Status status = db_->Put(write_options_, key, value);
    if (status.ok()) {
        return true;
    } else {
        SetErrorFromStatus(status);
        return false;
    }
}

bool RocksDBWrapper::Get(const std::string& key, std::string& value) {
    if (!CheckDBOpen()) return false;
    
    rocksdb::Status status = db_->Get(read_options_, key, &value);
    if (status.ok()) {
        return true;
    } else if (status.IsNotFound()) {
        SetError("Key not found");
        return false;
    } else {
        SetErrorFromStatus(status);
        return false;
    }
}

bool RocksDBWrapper::Delete(const std::string& key) {
    if (!CheckDBOpen()) return false;
    
    rocksdb::Status status = db_->Delete(write_options_, key);
    if (status.ok()) {
        return true;
    } else {
        SetErrorFromStatus(status);
        return false;
    }
}

bool RocksDBWrapper::Exists(const std::string& key) {
    if (!CheckDBOpen()) return false;
    
    std::string value;
    rocksdb::Status status = db_->Get(read_options_, key, &value);
    return status.ok();
}

RocksDBWrapper::BatchResult RocksDBWrapper::PutBatch(
    const std::unordered_map<std::string, std::string>& kvs) {
    
    BatchResult result{false, "", 0};
    
    if (!CheckDBOpen()) {
        result.error_msg = last_error_;
        return result;
    }
    
    rocksdb::WriteBatch batch;
    for (const auto& [key, value] : kvs) {
        batch.Put(key, value);
    }
    
    rocksdb::Status status = db_->Write(write_options_, &batch);
    if (status.ok()) {
        result.success = true;
        result.operations_count = kvs.size();
    } else {
        result.error_msg = status.ToString();
    }
    
    return result;
}

RocksDBWrapper::BatchResult RocksDBWrapper::DeleteBatch(
    const std::vector<std::string>& keys) {
    
    BatchResult result{false, "", 0};
    
    if (!CheckDBOpen()) {
        result.error_msg = last_error_;
        return result;
    }
    
    rocksdb::WriteBatch batch;
    for (const auto& key : keys) {
        batch.Delete(key);
    }
    
    rocksdb::Status status = db_->Write(write_options_, &batch);
    if (status.ok()) {
        result.success = true;
        result.operations_count = keys.size();
    } else {
        result.error_msg = status.ToString();
    }
    
    return result;
}

bool RocksDBWrapper::DeleteRange(const std::string &begin_key, const std::string &end_key) {
    rocksdb::Status status = db_->DeleteRange(rocksdb::WriteOptions(), db_->DefaultColumnFamily(), begin_key, end_key);
    return status.ok();
}

bool RocksDBWrapper::GetRange(const std::string& start_key, const std::string& end_key,
                             std::vector<std::pair<std::string, std::string>>& results) {
    
    if (!CheckDBOpen()) return false;
    
    results.clear();
    auto it = db_->NewIterator(read_options_);
    
    for (it->Seek(start_key); it->Valid() && it->key().ToString() <= end_key; it->Next()) {
        results.emplace_back(it->key().ToString(), it->value().ToString());
    }
    
    bool success = it->status().ok();
    if (!success) {
        SetErrorFromStatus(it->status());
    }
    
    delete it;
    return success;
}

void RocksDBWrapper::Iterate(const IterateCallback& callback) {
    if (!CheckDBOpen()) return;
    
    auto it = db_->NewIterator(read_options_);
    for (it->SeekToFirst(); it->Valid(); it->Next()) {
        if (!callback(it->key().ToString(), it->value().ToString())) {
            break;
        }
    }
    delete it;
}

void RocksDBWrapper::IteratePrefix(const std::string& prefix, const IterateCallback& callback) {
    if (!CheckDBOpen()) return;
    
    auto it = db_->NewIterator(read_options_);
    for (it->Seek(prefix); it->Valid() && it->key().starts_with(prefix); it->Next()) {
        if (!callback(it->key().ToString(), it->value().ToString())) {
            break;
        }
    }
    delete it;
}

bool RocksDBWrapper::CompactRange() {
    if (!CheckDBOpen()) return false;
    
    rocksdb::Status status = db_->CompactRange(rocksdb::CompactRangeOptions(), nullptr, nullptr);
    if (status.ok()) {
        return true;
    } else {
        SetErrorFromStatus(status);
        return false;
    }
}

bool RocksDBWrapper::Backup(const std::string& backup_path) {
    if (!CheckDBOpen()) return false;
    
    rocksdb::BackupEngine* backup_engine;
    rocksdb::Status status = rocksdb::BackupEngine::Open(
        rocksdb::Env::Default(), rocksdb::BackupableDBOptions(backup_path), &backup_engine);
    
    if (!status.ok()) {
        SetErrorFromStatus(status);
        return false;
    }
    
    std::unique_ptr<rocksdb::BackupEngine> backup_guard(backup_engine);
    status = backup_engine->CreateNewBackup(db_);
    
    if (status.ok()) {
        return true;
    } else {
        SetErrorFromStatus(status);
        return false;
    }
}

std::string RocksDBWrapper::GetStats() {
    if (!CheckDBOpen()) return "";
    
    std::string stats;
    db_->GetProperty("rocksdb.stats", &stats);
    return stats;
}

uint64_t RocksDBWrapper::GetApproximateSize() {
    if (!CheckDBOpen()) return 0;
    
    rocksdb::Range range("", "\xff");
    uint64_t size;
    db_->GetApproximateSizes(&range, 1, &size);
    return size;
}

std::string RocksDBWrapper::GetLastError() const {
    return last_error_;
}

void RocksDBWrapper::ClearError() {
    last_error_.clear();
}

void RocksDBWrapper::SetError(const std::string& error_msg) {
    last_error_ = error_msg;
}

void RocksDBWrapper::SetErrorFromStatus(const rocksdb::Status& status) {
    last_error_ = status.ToString();
}

bool RocksDBWrapper::CheckDBOpen() const {
    if (!db_) {
        last_error_ = "Database is not open";
        return false;
    }
    return true;
}