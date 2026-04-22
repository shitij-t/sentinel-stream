#pragma once

#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

template <typename T> class BoundedQueue {
public:
  explicit BoundedQueue(std::size_t capacity) : capacity_(capacity) {}
  bool push(T item);

  std::optional<T> pop();
  void close();

private:
  size_t capacity_;
  std::queue<T> queue_;
  mutable std::mutex mtx_;
  std::condition_variable not_empty_;
  std::condition_variable not_full_;
  bool closed_ = false;
};

template <typename T> bool BoundedQueue<T>::push(T item) {
  std::unique_lock<std::mutex> lck(mtx_);
  not_full_.wait(lck, [this] { return queue_.size() < capacity_ || closed_; });
  if (closed_)
    return false;
  queue_.push(std::move(item));
  not_empty_.notify_one();
  return true;
}

template <typename T> std::optional<T> BoundedQueue<T>::pop() {
  std::unique_lock<std::mutex> lck(mtx_);
  not_empty_.wait(lck, [this] { return !queue_.empty() || closed_; });
  if (queue_.empty())
    return std::nullopt;

  T item = std::move(queue_.front());
  queue_.pop();
  not_full_.notify_one();
  return item;
}

template <typename T> void BoundedQueue<T>::close() {
  std::lock_guard<std::mutex> lck(mtx_);
  closed_ = true;
  not_empty_.notify_all();
  not_full_.notify_all();
}