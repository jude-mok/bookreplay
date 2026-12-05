# BookReplay

A C++20 limit order book and market data replay engine focused on correctness, reproducible latency benchmarks, and documented data-structure trade-offs.

## Current status (v1 Baseline)

- **Core engine (`OrderBookV1`)**: Hand-written price-time priority matching engine supporting `add_order` (full/partial fills, multi-level sweeps), `cancel_order`, `best_bid`, and `best_ask`.
- **Correctness**: 19/19 unit tests passing with zero warnings and zero errors under AddressSanitizer & UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`).
- **Benchmarking**: Reproducible `-O2` latency (p50/p95/p99/p99.9 ns) and throughput benchmarks isolating `add_order` vs `cancel_order` to guide v2 optimization.

## Architecture (v1)

- **Price levels**: `std::map<int64_t, Orders, std::greater<int64_t>>` for bids (descending) and `std::map<int64_t, Orders>` for asks (ascending).
- **FIFO queue per price level**: `std::deque<PersonalOrder>` with cached `total_qty`.
- **v1 baseline cancellation**: Linear scan over `order_history` (`O(N)`) + price-level lookup + queue erase, intentionally profiled as the baseline before v2 `O(1)` hash-indexed optimization.

## Benchmarks (v1, Apple Silicon, Apple Clang `-std=c++20 -O2`)

> Note: `std::chrono::steady_clock` on Apple Silicon has ~41.7 ns tick granularity (24 MHz), so sub-50 ns individual samples quantize to 41–42 ns.

### 1. Mixed Replay (`100,000` events, 75% Add / 25% Cancel incl. ~5% invalid IDs, `seed=42`)
- **Trades generated**: `30,373` | **Cancels hit/miss**: `9,396 / 15,588`
- **Wall time**: `0.1490 s` | **Throughput**: `~671K ops/sec`

| Operation | Count | p50 | p95 | p99 | p99.9 | Mean |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| `add_order` | 75,016 | 42 ns | 167 ns | 292 ns | 1,375 ns | 59.6 ns |
| `cancel_order` | 24,984 | 5,584 ns | 11,292 ns | 12,375 ns | 19,417 ns | 5,686.5 ns |
| `all_events` | 100,000 | 42 ns | 8,833 ns | 11,583 ns | 15,833 ns | 1,465.4 ns |

### 2. Pure Add/Match Stress (`500,000` events, `seed=42`)
- **Trades generated**: `202,656`
- **Wall time**: `0.0243 s` | **Throughput**: `~20.6M ops/sec`

| Operation | Count | p50 | p95 | p99 | p99.9 | Mean |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| `add_order` | 500,000 | 41 ns | 84 ns | 125 ns | 792 ns | 32.0 ns |

**Profiling takeaway**: `add_order` runs at ~32–60 ns mean, whereas `cancel_order` dominates tail latency (~5.7 µs mean, ~12.4 µs p99) due to the `O(N)` history scan—a ~133x p50 gap that directly motivates v2.

## Planned v2 Optimizations

- Replace `O(N)` `order_history` scan with `O(1)` `std::unordered_map<OrderId, OrderLocation>` indexing.
- Compare `std::deque` Lazy Cancel vs `std::list` / pre-allocated Object Pool + Intrusive List under identical workloads.
- Add file-based CSV market data replay and `CMakeLists.txt` build targets.

## Repository layout

```text
include/       Public headers (PrototypeEngine.hpp)
src/           OrderBookV1 implementation (PrototypeEngine.cpp) and entry point (main.cpp)
tests/         Unit tests (test_order_book_v1.cpp)
benchmarks/    Latency & throughput benchmarks (bench_order_book_v1.cpp)
pre_practice/  Low-latency C++20 warm-up exercises (01–11)
```

## Build & Run

Requires a C++20 compiler (tested with Apple Clang on macOS Apple Silicon).

```bash
mkdir -p build

# 1) Run unit tests with AddressSanitizer + UndefinedBehaviorSanitizer
clang++ -std=c++20 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined \
  tests/test_order_book_v1.cpp src/PrototypeEngine.cpp -I include -o build/test_v1
./build/test_v1

# 2) Run -O2 latency & throughput benchmarks
clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic \
  benchmarks/bench_order_book_v1.cpp src/PrototypeEngine.cpp -I include -o build/bench_v1
./build/bench_v1
```
