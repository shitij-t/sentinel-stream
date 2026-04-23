#pragma once

#include <array>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>

class ShardedMap {
public:
  void increment(const std::string &key, long long amount = 1);
  long long get(const std::string &key) const;
  std::unordered_map<std::string, long long> snapshot() const;

private:
  static constexpr std::size_t NUM_SHARDS = 16;
  struct Shard {
    mutable std::mutex mtx;
    std::unordered_map<std::string, long long> data;
  };
  std::array<Shard, NUM_SHARDS> shards_;

  std::size_t shard_index(const std::string &key) const;
};

inline std::size_t ShardedMap::shard_index(const std::string &key) const {
  auto hash = std::hash<std::string>{}(key) & (NUM_SHARDS - 1);
  return hash;
}

inline void ShardedMap::increment(const std::string &key, long long amount) {
  auto index = shard_index(key);
  auto &[mtx, data] = shards_[index];
  std::lock_guard<std::mutex> lck(mtx);
  data[key] += amount;
}

inline long long ShardedMap::get(const std::string &key) const {
  auto index = shard_index(key);
  auto &[mtx, data] = shards_[index];
  std::lock_guard<std::mutex> lck(mtx);
  auto it = data.find(key);
  if (it != data.end()) {
    return it->second;
  }
  return 0LL;
}

inline std::unordered_map<std::string, long long> ShardedMap::snapshot() const {
  std::unordered_map<std::string, long long> res;
  for (auto &shard : shards_) {
    std::lock_guard<std::mutex> lck(shard.mtx);
    for (const auto &[key, val] : shard.data) {
      res[key] += val;
    }
  }
  return res;
}