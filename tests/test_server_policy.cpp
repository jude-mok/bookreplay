#include "../include/ServerPolicy.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string_view>

namespace {

struct TestStats {
  int passed = 0;
  int failed = 0;
};

void check(TestStats& stats, bool cond, std::string_view name) {
  if (cond) {
    ++stats.passed;
    std::cout << "[PASS] " << name << '\n';
  } else {
    ++stats.failed;
    std::cout << "[FAIL] " << name << '\n';
  }
}

void test_server_mode_parsing(TestStats& stats) {
  check(stats, bookreplay::parse_server_mode(nullptr) == bookreplay::ServerMode::Prod,
        "Unset BOOKREPLAY_MODE defaults to Prod");
  check(stats, bookreplay::parse_server_mode("") == bookreplay::ServerMode::Prod,
        "Empty BOOKREPLAY_MODE defaults to Prod");
  check(stats, bookreplay::parse_server_mode("prod") == bookreplay::ServerMode::Prod,
        "'prod' maps to Prod");
  check(stats, bookreplay::parse_server_mode("dev") == bookreplay::ServerMode::Dev,
        "'dev' maps to Dev");
  check(stats, bookreplay::parse_server_mode("DEV") == bookreplay::ServerMode::Dev,
        "'DEV' maps to Dev");
}

void test_replay_policy_limits(TestStats& stats) {
  using bookreplay::ServerMode;

  const auto p_neg = bookreplay::normalize_replay_request(-10, 25, ServerMode::Prod);
  check(stats, p_neg.events == 100 && p_neg.cancel_pct == 25 && p_neg.clamped,
        "Prod clamps negative events to 100");

  const auto p_over_max =
      bookreplay::normalize_replay_request(900000, 0, ServerMode::Prod);
  check(stats, p_over_max.events == 500000 && p_over_max.cancel_pct == 0 && p_over_max.clamped,
        "Prod clamps events > 500k down to 500k");

  const auto p_500k_high_cancel =
      bookreplay::normalize_replay_request(500000, 25, ServerMode::Prod);
  check(stats,
        p_500k_high_cancel.events == 500000 && p_500k_high_cancel.cancel_pct == 5 &&
            p_500k_high_cancel.clamped,
        "Prod clamps cancel_pct to 5% at 500k events");

  const auto p_50k_plus_one =
      bookreplay::normalize_replay_request(50001, 10, ServerMode::Prod);
  check(stats,
        p_50k_plus_one.events == 50001 && p_50k_plus_one.cancel_pct == 5 &&
            p_50k_plus_one.clamped,
        "Prod clamps cancel_pct to 5% above 50k events");

  const auto p_50k_over_cancel =
      bookreplay::normalize_replay_request(50000, 50, ServerMode::Prod);
  check(stats,
        p_50k_over_cancel.events == 50000 && p_50k_over_cancel.cancel_pct == 40 &&
            p_50k_over_cancel.max_cancels == 20000 && p_50k_over_cancel.clamped,
        "Prod caps <= 50k cancel_pct at 40% (20k cancels)");

  const auto p_50k_25 =
      bookreplay::normalize_replay_request(50000, 25, ServerMode::Prod);
  check(stats,
        p_50k_25.events == 50000 && p_50k_25.cancel_pct == 25 &&
            p_50k_25.max_cancels == 20000 && !p_50k_25.clamped,
        "Prod allows 50k events with 25% cancel without clamping");

  const auto d_500k_25 =
      bookreplay::normalize_replay_request(500000, 25, ServerMode::Dev);
  check(stats,
        d_500k_25.events == 500000 && d_500k_25.cancel_pct == 25 &&
            !d_500k_25.clamped,
        "Dev allows 500k events with 25% cancel unrestricted");
}

void test_order_and_session_validation(TestStats& stats) {
  check(stats, !bookreplay::is_valid_order_input(0, 10), "Rejects zero price");
  check(stats, !bookreplay::is_valid_order_input(10000, 0), "Rejects zero qty");
  check(stats, !bookreplay::is_valid_order_input(10000, 3000000000LL),
        "Rejects qty exceeding INT32_MAX");
  check(stats, !bookreplay::is_valid_order_input(10000, 1000001),
        "Rejects qty exceeding 1,000,000");
  check(stats, !bookreplay::is_valid_order_input(100000001, 10),
        "Rejects price exceeding 100,000,000");
  check(stats, bookreplay::is_valid_order_input(10005, 250),
        "Accepts valid order price and qty");

  check(stats, bookreplay::sanitize_session_id("") == "default",
        "Empty session id falls back to default");
  check(stats, bookreplay::sanitize_session_id("../etc/passwd") == "default",
        "Path traversal session id sanitized to default");
  check(stats, bookreplay::sanitize_session_id("abc\r\ndef") == "default",
        "CRLF session id sanitized to default");
  check(stats,
        bookreplay::sanitize_session_id(std::string(60, 'a')) == "default",
        "Oversized session id sanitized to default");
  check(stats,
        bookreplay::sanitize_session_id("sess_aB9-xyz") == "sess_aB9-xyz",
        "Valid alphanumeric/dash/underscore session id preserved");

  check(stats,
        bookreplay::extract_client_ip("203.0.113.9, 10.0.0.1", "127.0.0.1") ==
            "203.0.113.9",
        "extract_client_ip prefers first X-Forwarded-For hop");
  check(stats,
        bookreplay::extract_client_ip("", "127.0.0.1") == "127.0.0.1",
        "extract_client_ip falls back to peer IP when XFF empty");
  check(stats,
        bookreplay::extract_client_ip("bad\r\nip", "192.168.1.5") ==
            "192.168.1.5",
        "extract_client_ip rejects malformed XFF and uses peer IP");
}

void test_mock_pools_and_limiter(TestStats& stats) {
  const auto pools = bookreplay::build_mock_pools(bookreplay::ServerMode::Prod);
  check(stats, pools.match_500k.size() == 500000,
        "Prod builds 500k match-only mock pool");
  check(stats, pools.mixed_5pct_500k.size() == 500000,
        "Prod builds 500k 5%-cancel mock pool");
  check(stats, pools.mixed_40pct_50k.size() == 50000,
        "Prod builds 50k heavy-cancel mock pool");

  std::size_t cancels_5pct = 0;
  for (const auto& ev : pools.mixed_5pct_500k) {
    if (ev.is_cancel) ++cancels_5pct;
  }
  check(stats, cancels_5pct > 0 && cancels_5pct <= 25000,
        "5% 500k pool has <= 25,000 cancels");

  std::size_t cancels_40pct = 0;
  for (const auto& ev : pools.mixed_40pct_50k) {
    if (ev.is_cancel) ++cancels_40pct;
  }
  check(stats, cancels_40pct > 0 && cancels_40pct <= 20000,
        "50k heavy pool has <= 20,000 cancels");

  bookreplay::SlidingWindowLimiter limiter(3, std::chrono::milliseconds(1000));
  const auto t0 = std::chrono::steady_clock::now();
  check(stats,
        limiter.allow(t0) && limiter.allow(t0) && limiter.allow(t0) &&
            !limiter.allow(t0),
        "SlidingWindowLimiter blocks 4th request within window");
  check(stats, limiter.allow(t0 + std::chrono::milliseconds(1001)),
        "SlidingWindowLimiter allows request after window expires");
}

void test_latency_histogram_buckets(TestStats& stats) {
  check(stats, bookreplay::kLatencyHistBuckets == 10,
        "Latency histogram uses 10 log-scale buckets");
  check(stats, bookreplay::latency_bucket_index(0) == 0, "0 ns -> bucket 0");
  check(stats, bookreplay::latency_bucket_index(50) == 0, "50 ns -> bucket 0");
  check(stats, bookreplay::latency_bucket_index(51) == 1, "51 ns -> bucket 1");
  check(stats, bookreplay::latency_bucket_index(250) == 2, "250 ns -> bucket 2");
  check(stats, bookreplay::latency_bucket_index(1000) == 4, "1 us -> bucket 4");
  check(stats, bookreplay::latency_bucket_index(25000) == 7, "25 us -> bucket 7");
  check(stats, bookreplay::latency_bucket_index(150001) == 9,
        ">150 us -> bucket 9");
}

} // namespace

int main() {
  TestStats stats;
  test_server_mode_parsing(stats);
  test_replay_policy_limits(stats);
  test_order_and_session_validation(stats);
  test_mock_pools_and_limiter(stats);
  test_latency_histogram_buckets(stats);
  std::cout << "\n=== Summary: " << stats.passed << " passed, " << stats.failed
            << " failed ===\n";
  return stats.failed == 0 ? 0 : 1;
}
