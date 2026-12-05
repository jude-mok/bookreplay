#pragma once

#include "PrototypeEngine.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace bookreplay {

enum class ServerMode { Prod, Dev };

inline constexpr std::size_t kMinReplayEvents = 100;
inline constexpr std::size_t kMaxReplayEvents = 500'000;
inline constexpr std::size_t kProdSmallThreshold = 50'000;
inline constexpr int kProdLargeMaxCancelPct = 5;
inline constexpr int kProdSmallMaxCancelPct = 40;
inline constexpr std::size_t kProdSmallMaxCancels = 20'000;
inline constexpr int kDevMaxCancelPct = 50;
inline constexpr std::int64_t kMaxOrderPrice = 100'000'000;
inline constexpr std::int64_t kMaxOrderQty = 1'000'000;

inline ServerMode parse_server_mode(const char* env_val) {
  if (env_val == nullptr) return ServerMode::Prod;
  std::string lower(env_val);
  std::transform(lower.begin(), lower.end(), lower.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  if (lower == "dev") return ServerMode::Dev;
  return ServerMode::Prod;
}

struct ReplayRequestPolicy {
  std::size_t events = 10'000;
  int cancel_pct = 0;
  std::size_t max_cancels = 0;
  bool clamped = false;
};

inline ReplayRequestPolicy normalize_replay_request(std::int64_t raw_events,
                                                    std::int64_t raw_cancel_pct,
                                                    ServerMode mode) {
  ReplayRequestPolicy out{};
  if (raw_events < static_cast<std::int64_t>(kMinReplayEvents)) {
    out.events = kMinReplayEvents;
    out.clamped = true;
  } else if (raw_events > static_cast<std::int64_t>(kMaxReplayEvents)) {
    out.events = kMaxReplayEvents;
    out.clamped = true;
  } else {
    out.events = static_cast<std::size_t>(raw_events);
  }

  std::int64_t pct = raw_cancel_pct;
  if (pct < 0) {
    pct = 0;
    out.clamped = true;
  }

  if (mode == ServerMode::Prod) {
    if (out.events > kProdSmallThreshold) {
      if (pct > kProdLargeMaxCancelPct) {
        pct = kProdLargeMaxCancelPct;
        out.clamped = true;
      }
      out.cancel_pct = static_cast<int>(pct);
      out.max_cancels =
          (out.events * static_cast<std::size_t>(out.cancel_pct)) / 100;
    } else {
      if (pct > kProdSmallMaxCancelPct) {
        pct = kProdSmallMaxCancelPct;
        out.clamped = true;
      }
      out.cancel_pct = static_cast<int>(pct);
      out.max_cancels =
          out.cancel_pct == 0 ? 0 : kProdSmallMaxCancels;
    }
  } else {
    if (pct > kDevMaxCancelPct) {
      pct = kDevMaxCancelPct;
      out.clamped = true;
    }
    out.cancel_pct = static_cast<int>(pct);
    out.max_cancels = out.cancel_pct == 0 ? 0 : out.events;
  }

  return out;
}

inline bool is_valid_order_input(std::int64_t price, std::int64_t qty) {
  return price >= 1 && price <= kMaxOrderPrice && qty >= 1 &&
         qty <= kMaxOrderQty;
}

inline std::string sanitize_session_id(std::string_view raw) {
  if (raw.empty() || raw.size() > 48) return "default";
  for (unsigned char c : raw) {
    if (!(std::isalnum(c) || c == '_' || c == '-')) {
      return "default";
    }
  }
  return std::string(raw);
}

inline std::string extract_client_ip(std::string_view x_forwarded_for,
                                     std::string_view peer_ip) {
  auto is_valid_ip = [](std::string_view sv) {
    if (sv.empty() || sv.size() > 64) return false;
    for (unsigned char c : sv) {
      if (!(std::isxdigit(c) || c == '.' || c == ':' || c == '_' || c == '-')) {
        return false;
      }
    }
    return true;
  };

  if (!x_forwarded_for.empty()) {
    const std::size_t comma = x_forwarded_for.find(',');
    std::string_view first =
        (comma == std::string_view::npos) ? x_forwarded_for
                                          : x_forwarded_for.substr(0, comma);
    while (!first.empty() && first.front() == ' ') first.remove_prefix(1);
    while (!first.empty() && first.back() == ' ') first.remove_suffix(1);
    if (is_valid_ip(first)) return std::string(first);
  }
  if (is_valid_ip(peer_ip)) return std::string(peer_ip);
  return "local";
}

struct MockEvent {
  bool is_cancel = false;
  PersonalOrder order{};
  std::uint64_t cancel_id = 0;
};

struct MockPools {
  std::vector<MockEvent> match_500k;
  std::vector<MockEvent> mixed_5pct_500k;
  std::vector<MockEvent> mixed_25pct_100k;
  std::vector<MockEvent> mixed_40pct_50k;
  std::vector<MockEvent> mixed_25pct_500k_dev;
};

inline std::vector<MockEvent> generate_mock_pool(std::size_t num_events,
                                                 int cancel_pct,
                                                 std::size_t max_cancels,
                                                 std::uint64_t seed = 42) {
  std::mt19937_64 rng(seed);
  std::normal_distribution<double> offset_dist(0.0, 10.0);
  std::uniform_int_distribution<int> side_dist(0, 1);
  std::uniform_int_distribution<std::int32_t> qty_dist(1, 50);
  std::uniform_int_distribution<int> action_dist(0, 99);

  std::vector<MockEvent> pool;
  pool.reserve(num_events);

  std::vector<std::uint64_t> active_ids;
  active_ids.reserve(num_events);
  std::uint64_t next_id = 1;
  std::size_t cancels_emitted = 0;
  const int invalid_pct = cancel_pct > 0 ? std::min(5, std::max(1, cancel_pct / 5)) : 0;

  for (std::size_t i = 0; i < num_events; ++i) {
    const int roll = action_dist(rng);
    const bool under_cap =
        cancels_emitted < max_cancels &&
        (cancels_emitted + 1) * 100 <=
            (i + 1) * static_cast<std::size_t>(cancel_pct);

    if (cancel_pct > 0 && under_cap && roll < invalid_pct) {
      pool.push_back({true, {}, 900'000'000ULL + i});
      ++cancels_emitted;
      continue;
    }

    if (cancel_pct > 0 && under_cap && !active_ids.empty() && roll < cancel_pct) {
      std::uniform_int_distribution<std::size_t> pick(0, active_ids.size() - 1);
      const std::size_t idx = pick(rng);
      const std::uint64_t tid = active_ids[idx];
      active_ids[idx] = active_ids.back();
      active_ids.pop_back();
      pool.push_back({true, {}, tid});
      ++cancels_emitted;
      continue;
    }

    const bool is_buy = (side_dist(rng) == 1);
    const auto offset = static_cast<std::int64_t>(offset_dist(rng));
    const std::int64_t base = is_buy ? 9996 : 10004;
    const std::int64_t price = std::max<std::int64_t>(1, base + offset);
    const std::int32_t qty = qty_dist(rng);
    const std::uint64_t id = next_id++;
    active_ids.push_back(id);
    pool.push_back({false, {price, id, qty, is_buy}, 0});
  }

  return pool;
}

inline MockPools build_mock_pools(ServerMode mode) {
  MockPools pools;
  pools.match_500k = generate_mock_pool(kMaxReplayEvents, 0, 0, 42);
  pools.mixed_5pct_500k = generate_mock_pool(
      kMaxReplayEvents, kProdLargeMaxCancelPct,
      (kMaxReplayEvents * kProdLargeMaxCancelPct) / 100, 42);
  pools.mixed_25pct_100k =
      generate_mock_pool(100'000, 25, 25'000, 42);
  pools.mixed_40pct_50k = generate_mock_pool(
      kProdSmallThreshold, kProdSmallMaxCancelPct, kProdSmallMaxCancels, 42);
  if (mode == ServerMode::Dev) {
    pools.mixed_25pct_500k_dev =
        generate_mock_pool(kMaxReplayEvents, 25, kMaxReplayEvents, 42);
  }
  return pools;
}

inline const std::vector<MockEvent>& select_mock_pool(
    const MockPools& pools, const ReplayRequestPolicy& policy,
    ServerMode mode) {
  if (policy.cancel_pct == 0) {
    return pools.match_500k;
  }
  if (mode == ServerMode::Dev &&
      policy.events > kProdSmallThreshold &&
      policy.cancel_pct > kProdLargeMaxCancelPct &&
      !pools.mixed_25pct_500k_dev.empty()) {
    return pools.mixed_25pct_500k_dev;
  }
  if (policy.events > kProdSmallThreshold ||
      policy.cancel_pct <= kProdLargeMaxCancelPct) {
    return pools.mixed_5pct_500k;
  }
  if (policy.cancel_pct <= 25) {
    return pools.mixed_25pct_100k;
  }
  return pools.mixed_40pct_50k;
}

inline constexpr std::size_t kLatencyHistBuckets = 10;

inline std::size_t latency_bucket_index(std::int64_t ns) {
  static constexpr std::array<std::int64_t, kLatencyHistBuckets - 1> kBounds = {
      50, 100, 250, 500, 1'000, 5'000, 20'000, 50'000, 150'000};
  for (std::size_t i = 0; i < kBounds.size(); ++i) {
    if (ns <= kBounds[i]) return i;
  }
  return kLatencyHistBuckets - 1;
}

class SlidingWindowLimiter {
public:
  SlidingWindowLimiter(std::size_t max_hits, std::chrono::milliseconds window)
      : max_hits_(max_hits), window_(window) {}

  bool allow(std::chrono::steady_clock::time_point now) {
    while (!hits_.empty() && (now - hits_.front()) >= window_) {
      hits_.pop_front();
    }
    if (hits_.size() >= max_hits_) return false;
    hits_.push_back(now);
    return true;
  }

private:
  std::size_t max_hits_;
  std::chrono::milliseconds window_;
  std::deque<std::chrono::steady_clock::time_point> hits_;
};

} // namespace bookreplay
