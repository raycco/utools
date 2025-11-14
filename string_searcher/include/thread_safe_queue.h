#ifndef QUEUE_H
#define QUEUE_H

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

namespace string_searcher {

template <typename T> 
class ThreadSafeQueue {
public:
  // 构造函数，默认无容量限制
  explicit ThreadSafeQueue(size_t capacity = 0)
      : capacity_(capacity), shutdown_(false) {}
  // 析构函数
  ~ThreadSafeQueue() { shutdown(); }

  // 禁止拷贝
  ThreadSafeQueue(const ThreadSafeQueue &) = delete;
  ThreadSafeQueue &operator=(const ThreadSafeQueue &) = delete;

  // 设置队列容量
  void setCapacity(size_t capacity) {
    std::lock_guard<std::mutex> lock(mutex_);
    capacity_ = capacity;
    // 如果新的容量比当前队列小，需要唤醒等待的线程
    if (capacity > 0 && queue_.size() < capacity) {
      not_full_.notify_all();
    }
  }

  // 获取队列容量
  size_t capacity() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return capacity_;
  }

  // 获取当前队列大小
  size_t size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
  }

  // 检查队列是否为空
  bool empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.empty();
  }

  // 检查队列是否已满
  bool full() const {
    if (capacity_ == 0)
      return false; // 无容量限制
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size() >= capacity_;
  }

  // 阻塞推送元素，如果队列满则等待
  bool push(const T &item) {
    std::unique_lock<std::mutex> lock(mutex_);

    // 等待队列不满或关闭
    not_full_.wait(lock, [this]() {
      return shutdown_ || capacity_ == 0 || queue_.size() < capacity_;
    });

    if (shutdown_)
      return false;

    queue_.push(item);
    lock.unlock();
    not_empty_.notify_one();
    return true;
  }

  // 移动版本的推送
  bool push(T &&item) {
    std::unique_lock<std::mutex> lock(mutex_);

    // 等待队列不满或关闭
    not_full_.wait(lock, [this]() {
      return shutdown_ || capacity_ == 0 || queue_.size() < capacity_;
    });

    if (shutdown_)
      return false;

    queue_.push(std::move(item));
    lock.unlock();
    not_empty_.notify_one();
    return true;
  }

  // 尝试推送元素，不阻塞
  bool try_push(const T &item) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (shutdown_)
      return false;
    if (capacity_ > 0 && queue_.size() >= capacity_)
      return false;

    queue_.push(item);
    not_empty_.notify_one();
    return true;
  }

  // 带超时的推送
  template <typename Rep, typename Period>
  bool push_for(const T &item,
                const std::chrono::duration<Rep, Period> &timeout) {
    std::unique_lock<std::mutex> lock(mutex_);

    // 等待队列不满或关闭或超时
    if (!not_full_.wait_for(lock, timeout, [this]() {
          return shutdown_ || capacity_ == 0 || queue_.size() < capacity_;
        })) {
      return false; // 超时
    }

    if (shutdown_)
      return false;

    queue_.push(item);
    lock.unlock();
    not_empty_.notify_one();
    return true;
  }

  // 阻塞弹出元素，如果队列空则等待
  bool pop(T &item) {
    std::unique_lock<std::mutex> lock(mutex_);

    // 等待队列不空或关闭
    not_empty_.wait(lock, [this]() { return shutdown_ || !queue_.empty(); });

    if (shutdown_ && queue_.empty())
      return false;

    item = std::move(queue_.front());
    queue_.pop();
    lock.unlock();
    not_full_.notify_one();
    return true;
  }

  // 尝试弹出元素，不阻塞
  bool try_pop(T &item) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (queue_.empty())
      return false;

    item = std::move(queue_.front());
    queue_.pop();
    not_full_.notify_one();
    return true;
  }

  // 带超时的弹出
  template <typename Rep, typename Period>
  bool pop_for(T &item, const std::chrono::duration<Rep, Period> &timeout) {
    std::unique_lock<std::mutex> lock(mutex_);

    // 等待队列不空或关闭或超时
    if (!not_empty_.wait_for(
            lock, timeout, [this]() { return shutdown_ || !queue_.empty(); })) {
      return false; // 超时
    }

    if (shutdown_ && queue_.empty())
      return false;

    item = std::move(queue_.front());
    queue_.pop();
    lock.unlock();
    not_full_.notify_one();
    return true;
  }

  // 非阻塞获取队首元素（不弹出）
  std::optional<T> front() const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (queue_.empty())
      return std::nullopt;
    return queue_.front();
  }

  // 清空队列
  void clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    while (!queue_.empty()) {
      queue_.pop();
    }
    not_full_.notify_all();
  }

  // 关闭队列，唤醒所有等待线程
  void shutdown() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      shutdown_ = true;
    }
    not_empty_.notify_all();
    not_full_.notify_all();
  }

  // 检查队列是否已关闭
  bool is_shutdown() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return shutdown_;
  }
private:
  mutable std::mutex mutex_;
  std::condition_variable not_empty_;
  std::condition_variable not_full_;
  std::queue<T> queue_;
  size_t capacity_;
  bool shutdown_;
};
} // namespace string_searcher
#endif