#include "../include/PrototypeEngine.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

namespace {

enum class EventType : std::uint8_t { Add, Cancel };

struct SampleEvent {
  EventType type;
  bookreplay::PersonalOrder order;
  std::uint64_t cancel_id;
};

std::vector<SampleEvent> generate_workload(std::size_t num_events,
                                           int cancel_pct,
                                           int invalid_cancel_pct,
                                           std::uint64_t seed) {
  std::mt19937_64 rng(seed);

  // Price ticks around $100.00 (10000 cents) with narrow clustering around mid
  std::normal_distribution<double> price_offset_dist(0.0, 12.0);
  std::uniform_int_distribution<int> side_dist(0, 1);
  std::uniform_int_distribution<std::int32_t> qty_dist(1, 50);
  std::uniform_int_distribution<int> action_dist(0, 99);

  std::vector<SampleEvent> events;
  events.reserve(num_events);

  std::vector<std::uint64_t> active_ids;
  active_ids.reserve(num_events);

  std::uint64_t next_id = 1;
  for (std::size_t i = 0; i < num_events; ++i) {
    const int roll = action_dist(rng);

    // Invalid / nonexistent ID cancels (edge-case stress)
    if (roll < invalid_cancel_pct) {
      const std::uint64_t bogus_id = 900'000'000ULL + i;
      events.push_back(SampleEvent{EventType::Cancel, {}, bogus_id});
      continue;
    }

    // Valid active-order cancels
    if (!active_ids.empty() && roll < cancel_pct) {
      std::uniform_int_distribution<std::size_t> pick(0, active_ids.size() - 1);
      const std::size_t idx = pick(rng);
      const std::uint64_t target_id = active_ids[idx];
      active_ids[idx] = active_ids.back();
      active_ids.pop_back();

      events.push_back(SampleEvent{EventType::Cancel, {}, target_id});
      continue;
    }

    const bool is_buy = (side_dist(rng) == 1);
    const auto offset = static_cast<std::int64_t>(price_offset_dist(rng));
    const std::int64_t base_price = is_buy ? 9995 : 10005;
    const std::int64_t price = std::max<std::int64_t>(1, base_price + offset);
    const std::int32_t qty = qty_dist(rng);

    const std::uint64_t id = next_id++;
    active_ids.push_back(id);

    events.push_back(SampleEvent{
        EventType::Add,
        bookreplay::PersonalOrder{price, id, qty, is_buy},
        0,
    });
  }

  return events;
}

struct LatencySummary {
  std::size_t count = 0;
  double mean_ns = 0.0;
  std::int64_t min_ns = 0;
  std::int64_t p50_ns = 0;
  std::int64_t p95_ns = 0;
  std::int64_t p99_ns = 0;
  std::int64_t p999_ns = 0;
  std::int64_t max_ns = 0;
};

std::int64_t percentile_sorted(const std::vector<std::int64_t>& sorted,
                               double p) {
  if (sorted.empty()) return 0;
  const double raw_idx = p * static_cast<double>(sorted.size() - 1);
  const auto idx = static_cast<std::size_t>(raw_idx);
  return sorted[idx];
}

LatencySummary summarize_latencies(std::vector<std::int64_t> samples) {
  LatencySummary s;
  if (samples.empty()) return s;

  std::sort(samples.begin(), samples.end());
  const std::int64_t total =
      std::accumulate(samples.begin(), samples.end(), std::int64_t{0});

  s.count = samples.size();
  s.mean_ns = static_cast<double>(total) / static_cast<double>(samples.size());
  s.min_ns = samples.front();
  s.p50_ns = percentile_sorted(samples, 0.50);
  s.p95_ns = percentile_sorted(samples, 0.95);
  s.p99_ns = percentile_sorted(samples, 0.99);
  s.p999_ns = percentile_sorted(samples, 0.999);
  s.max_ns = samples.back();
  return s;
}

void print_summary(const char* label, const LatencySummary& s) {
  if (s.count == 0) return;
  std::cout << std::left << std::setw(14) << label << " | count=" << std::setw(7)
            << s.count << " | p50=" << std::setw(6) << s.p50_ns << " ns"
            << " | p95=" << std::setw(7) << s.p95_ns << " ns"
            << " | p99=" << std::setw(7) << s.p99_ns << " ns"
            << " | p99.9=" << std::setw(8) << s.p999_ns << " ns"
            << " | mean=" << std::fixed << std::setprecision(1) << s.mean_ns
            << " ns\n";
}

void run_scenario(const char* title, std::size_t num_events, int cancel_pct,
                  int invalid_cancel_pct, std::uint64_t seed) {
  const auto workload =
      generate_workload(num_events, cancel_pct, invalid_cancel_pct, seed);

  std::vector<std::int64_t> add_latencies_ns;
  std::vector<std::int64_t> cancel_latencies_ns;
  std::vector<std::int64_t> all_latencies_ns;
  add_latencies_ns.reserve(num_events);
  cancel_latencies_ns.reserve(num_events / 3);
  all_latencies_ns.reserve(num_events);

  OrderBookV1 book;
  std::size_t total_trades = 0;
  std::size_t cancel_ok = 0;
  std::size_t cancel_miss = 0;

  const auto bench_start = std::chrono::steady_clock::now();
  for (const auto& ev : workload) {
    const auto t0 = std::chrono::steady_clock::now();
    if (ev.type == EventType::Add) {
      auto trades = book.add_order(ev.order);
      total_trades += trades.size();
      const auto t1 = std::chrono::steady_clock::now();
      const auto ns =
          std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
      add_latencies_ns.push_back(ns);
      all_latencies_ns.push_back(ns);
    } else {
      if (book.cancel_order(ev.cancel_id)) {
        ++cancel_ok;
      } else {
        ++cancel_miss;
      }
      const auto t1 = std::chrono::steady_clock::now();
      const auto ns =
          std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
      cancel_latencies_ns.push_back(ns);
      all_latencies_ns.push_back(ns);
    }
  }
  const auto bench_end = std::chrono::steady_clock::now();

  const double total_sec =
      std::chrono::duration<double>(bench_end - bench_start).count();
  const double throughput = static_cast<double>(num_events) / total_sec;

  std::cout << "=== " << title << " (events=" << num_events
            << ", seed=" << seed << ") ===\n";
  std::cout << "Trades: " << total_trades << " | Cancels hit/miss: " << cancel_ok
            << "/" << cancel_miss << '\n';
  std::cout << "Wall time: " << std::fixed << std::setprecision(4) << total_sec
            << " s | Throughput: " << std::setprecision(0) << throughput
            << " ops/sec\n";

  print_summary("add_order", summarize_latencies(add_latencies_ns));
  print_summary("cancel_order", summarize_latencies(cancel_latencies_ns));
  print_summary("all_events", summarize_latencies(all_latencies_ns));
  std::cout << '\n';
}

} // namespace

int main() {
  // Warmup pass so allocator / instruction cache settles
  {
    OrderBookV1 warmup_book;
    const auto warmup = generate_workload(2000, 20, 5, 999);
    volatile std::size_t sink = 0;
    for (const auto& ev : warmup) {
      if (ev.type == EventType::Add) {
        sink += warmup_book.add_order(ev.order).size();
      } else {
        sink += warmup_book.cancel_order(ev.cancel_id) ? 1 : 0;
      }
    }
    (void)sink;
  }

  // Scenario 1: Realistic mixed replay (100K events: ~75% Add, ~25% Cancel incl. ~5% invalid)
  run_scenario("Mixed Replay (75% Add / 25% Cancel)", 100'000, 25, 5, 42);

  // Scenario 2: Pure Add/Match stress test (500K events, isolates matching engine from O(N) cancel)
  run_scenario("Add/Match Only Stress", 500'000, 0, 0, 42);

  return 0;
}
