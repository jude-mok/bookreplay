# BookReplay

A C++20 limit order book (`OrderBookV1`), market data replay engine, and live Bloomberg × Toss-inspired web terminal focused on correctness, reproducible nanosecond telemetry, and documented data-structure trade-offs.

## Current status (v1 Full-Stack & Railway Ready)

- **Core engine (`OrderBookV1`)**: Hand-written price-time priority matching engine supporting `add_order` (full/partial fills, multi-level sweeps), `cancel_order`, `best_bid`, `best_ask`, plus read-only depth/order snapshot helpers.
- **Correctness**: 24/24 engine unit tests and 30/30 server policy/input-guard unit tests passing with zero warnings under AddressSanitizer & UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`).
- **Live Web Terminal (`BKRX` Mock Equity)**: Zero-dependency POSIX C++20 HTTP server (`server/bookreplay_server.cpp`) + Vanilla JS/CSS UI (`frontend/`) showing live Top-12 depth ladder, trade tape, startup baseline performance, and interactive 500K Mock Pool replay telemetry.
- **Production Hardening (`BOOKREPLAY_MODE=prod`)**:
  - Pre-generated immutable 500K mock pools (no user-uploaded datasets).
  - Hard cancel guard for v1 `O(N)` protection: `events > 50,000` caps `cancel_pct <= 5%`; `events <= 50,000` caps cancels at `<= 20,000` (`<= 40%`).
  - `3s` socket timeouts (`SO_RCVTIMEO`/`SO_SNDTIMEO`), `16 KB` HTTP payload cap, sanitized `X-Session-Id`, LRU session eviction (128 sessions), and per-session + global rate limits (`429`).

## Architecture (v1)

- **Price levels**: `std::map<int64_t, Orders, std::greater<int64_t>>` for bids (descending) and `std::map<int64_t, Orders>` for asks (ascending).
- **FIFO queue per price level**: `std::deque<PersonalOrder>` with cached `total_qty`.
- **v1 baseline cancellation**: Linear scan over `order_history` (`O(N)`) + price-level lookup + queue erase, intentionally profiled as the baseline before v2 `O(1)` hash-indexed optimization.

## Benchmarks (v1, Apple Silicon, Apple Clang `-std=c++20 -O2`)

> Note: `std::chrono::steady_clock` on Apple Silicon has ~41.7 ns tick granularity (24 MHz), so sub-50 ns individual samples quantize to 41–42 ns.

### 1. Mixed Replay (`100,000` events, 75% Add / 25% Cancel incl. ~5% invalid IDs, `seed=42`)
- **Trades generated**: `30,373` | **Cancels hit/miss**: `9,396 / 15,588`
- **Wall time**: `0.1503 s` | **Throughput**: `~665K ops/sec`

| Operation | Count | p50 | p95 | p99 | p99.9 | Mean |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| `add_order` | 75,016 | 42 ns | 167 ns | 292 ns | 3,458 ns | 65.8 ns |
| `cancel_order` | 24,984 | 5,417 ns | 11,625 ns | 15,708 ns | 25,000 ns | 5,709.0 ns |
| `all_events` | 100,000 | 42 ns | 8,916 ns | 11,917 ns | 21,042 ns | 1,475.7 ns |

### 2. Pure Add/Match Stress (`500,000` events, `seed=42`)
- **Trades generated**: `202,656`
- **Wall time**: `0.0250 s` | **Throughput**: `~20.0M ops/sec`

| Operation | Count | p50 | p95 | p99 | p99.9 | Mean |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| `add_order` | 500,000 | 41 ns | 84 ns | 125 ns | 917 ns | 33.4 ns |

## Repository layout

```text
include/       Public headers (PrototypeEngine.hpp, ServerPolicy.hpp)
src/           OrderBookV1 implementation (PrototypeEngine.cpp) and CLI demo (main.cpp)
server/        Zero-dependency C++20 HTTP server (bookreplay_server.cpp)
frontend/      Bloomberg × Toss web terminal (index.html, styles.css, app.js)
tests/         Unit tests (test_order_book_v1.cpp, test_server_policy.cpp)
benchmarks/    Latency & throughput benchmarks (bench_order_book_v1.cpp)
Dockerfile     Static-linked multi-stage Debian Bookworm container (non-root, prod mode)
pre_practice/  Low-latency C++20 warm-up exercises (01–11)
```

## Build & Run

Requires a C++20 compiler (tested with Apple Clang on macOS Apple Silicon and GCC 13 in Docker).

```bash
mkdir -p build

# 1) Run unit tests (engine + server policy) with ASan + UBSan
clang++ -std=c++20 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined \
  tests/test_order_book_v1.cpp src/PrototypeEngine.cpp -I include -o build/test_v1
./build/test_v1

clang++ -std=c++20 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined \
  tests/test_server_policy.cpp src/PrototypeEngine.cpp -I include -o build/test_policy
./build/test_policy

# 2) Run -O2 latency & throughput benchmarks
clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic \
  benchmarks/bench_order_book_v1.cpp src/PrototypeEngine.cpp -I include -o build/bench_v1
./build/bench_v1

# 3) Run the live C++20 HTTP server + Web Terminal
clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic \
  server/bookreplay_server.cpp src/PrototypeEngine.cpp -I include -o build/bookreplay_server

# Production mode (strict 500K mock pool + cancel caps + rate limits)
./build/bookreplay_server

# Local dev mode (unrestricted cancel ratios & no cooldown)
BOOKREPLAY_MODE=dev ./build/bookreplay_server
```

## Railway Deployment & Cost-Protection Checklist (`main` vs `dev`)

- **Branch workflow**: Develop and test on `dev`; merge into `main` only when ready to ship. Connect Railway only to `main` and disable PR Preview Environments / `dev` auto-deploys.
- **Billing Hard Cap**: Set a **Hard Usage Limit** + custom email alerts in Railway Workspace Billing settings.
- **Serverless / App Sleeping**: Enable **Serverless (App Sleeping)** on the Railway service so idle periods spin down to zero compute usage (do not attach external uptime pingers).
- **Single Replica**: Keep `Replicas = 1` with autoscaling off.
