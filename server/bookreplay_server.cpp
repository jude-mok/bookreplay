#include "../include/PrototypeEngine.hpp"
#include "../include/ServerPolicy.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace {

volatile std::sig_atomic_t g_running = 1;

void handle_shutdown_signal(int) { g_running = 0; }

struct TradeRecord {
  std::uint64_t seq = 0;
  std::int64_t price = 0;
  std::int32_t qty = 0;
  bool aggressor_is_buy = true;
};

struct LatencyStats {
  std::size_t count = 0;
  double mean_ns = 0.0;
  std::int64_t p50_ns = 0;
  std::int64_t p95_ns = 0;
  std::int64_t p99_ns = 0;
  std::int64_t max_ns = 0;
  std::array<std::size_t, bookreplay::kLatencyHistBuckets> hist{};
};

struct ReplaySummary {
  bool has_data = false;
  bool is_manual = false;
  bool clamped = false;
  std::size_t total_events = 0;
  int cancel_pct = 0;
  std::size_t total_trades = 0;
  std::size_t cancel_ok = 0;
  std::size_t cancel_miss = 0;
  double wall_ms = 0.0;
  double throughput_ops = 0.0;
  LatencyStats add_stats;
  LatencyStats cancel_stats;
};

struct EngineBaseline {
  ReplaySummary match_500k;
  ReplaySummary mixed_100k;
};

constexpr std::size_t kMaxRecentTrades = 40;
constexpr std::size_t kMaxSessions = 16;
constexpr auto kSessionIdleTtl = std::chrono::minutes(10);
constexpr std::size_t kMaxHttpBytes = 16 * 1024;
constexpr auto kReplaySessionCooldown = std::chrono::milliseconds(1500);

constexpr std::size_t kMaxManualOrdersPerReset = 5'000;

struct SessionState {
  OrderBookV1 book;
  std::string owner_ip;
  std::uint64_t next_order_id = 1;
  std::uint64_t next_trade_seq = 1;
  std::deque<TradeRecord> recent_trades;
  std::int64_t last_add_ns = 0;
  std::int64_t last_cancel_ns = 0;
  std::size_t total_orders_submitted = 0;
  std::size_t total_trades_executed = 0;
  std::size_t manual_orders_since_reset = 0;
  std::vector<std::int64_t> manual_add_samples;
  std::vector<std::int64_t> manual_cancel_samples;
  std::size_t manual_trades_count = 0;
  std::size_t manual_cancel_ok = 0;
  std::size_t manual_cancel_miss = 0;
  ReplaySummary last_replay;
  std::chrono::steady_clock::time_point last_access =
      std::chrono::steady_clock::now();
  std::chrono::steady_clock::time_point last_replay_at{};
  bookreplay::SlidingWindowLimiter write_limiter{60, std::chrono::seconds(10)};
};

void reset_manual_telemetry(SessionState& s) {
  s.manual_orders_since_reset = 0;
  s.manual_add_samples.clear();
  s.manual_cancel_samples.clear();
  s.manual_trades_count = 0;
  s.manual_cancel_ok = 0;
  s.manual_cancel_miss = 0;
}

void seed_initial_book(SessionState& s) {
  s.book = OrderBookV1{};
  s.recent_trades.clear();
  s.next_order_id = 1;
  s.next_trade_seq = 1;
  s.total_orders_submitted = 0;
  s.total_trades_executed = 0;
  reset_manual_telemetry(s);
  s.last_add_ns = 0;
  s.last_cancel_ns = 0;

  struct SeedLevel {
    std::int64_t price;
    std::int32_t qty;
    bool is_buy;
  };
  const SeedLevel seeds[] = {
      {9998, 45, true},  {9998, 30, true},  {9997, 80, true},
      {9996, 120, true}, {9995, 65, true},  {9994, 150, true},
      {9993, 90, true},  {9992, 110, true}, {9991, 200, true},
      {10002, 40, false}, {10002, 25, false}, {10003, 75, false},
      {10004, 110, false}, {10005, 95, false}, {10006, 140, false},
      {10007, 85, false}, {10008, 130, false}, {10009, 180, false},
  };
  for (const auto& item : seeds) {
    bookreplay::PersonalOrder o{item.price, s.next_order_id++, item.qty,
                                item.is_buy};
    s.book.add_order(o);
    ++s.total_orders_submitted;
  }
}

SessionState& get_session(
    std::unordered_map<std::string, SessionState>& sessions,
    const std::string& sid, const std::string& client_ip,
    bookreplay::ServerMode mode) {
  const auto now = std::chrono::steady_clock::now();
  for (auto it = sessions.begin(); it != sessions.end();) {
    if (it->first != sid && (now - it->second.last_access) > kSessionIdleTtl) {
      it = sessions.erase(it);
    } else {
      ++it;
    }
  }
  auto it = sessions.find(sid);
  if (it != sessions.end()) {
    it->second.last_access = now;
    it->second.owner_ip = client_ip;
    return it->second;
  }
  if (mode == bookreplay::ServerMode::Prod) {
    // Enforce strictly 1 OrderBookV1 per client IP (prevents session-id spoofing)
    for (auto ip_it = sessions.begin(); ip_it != sessions.end();) {
      if (ip_it->second.owner_ip == client_ip) {
        ip_it = sessions.erase(ip_it);
      } else {
        ++ip_it;
      }
    }
  }
  if (sessions.size() >= kMaxSessions) {
    auto oldest = std::min_element(
        sessions.begin(), sessions.end(), [](const auto& a, const auto& b) {
          return a.second.last_access < b.second.last_access;
        });
    if (oldest != sessions.end()) {
      sessions.erase(oldest);
    }
  }
  auto& created = sessions[sid];
  created.owner_ip = client_ip;
  seed_initial_book(created);
  created.last_access = now;
  return created;
}

std::int64_t percentile_sorted(const std::vector<std::int64_t>& sorted,
                               double p) {
  if (sorted.empty()) return 0;
  const auto idx = static_cast<std::size_t>(
      p * static_cast<double>(sorted.size() - 1));
  return sorted[idx];
}

LatencyStats compute_stats(std::vector<std::int64_t> samples) {
  LatencyStats st;
  if (samples.empty()) return st;
  for (const auto ns : samples) {
    ++st.hist[bookreplay::latency_bucket_index(ns)];
  }
  std::sort(samples.begin(), samples.end());
  const std::int64_t sum =
      std::accumulate(samples.begin(), samples.end(), std::int64_t{0});
  st.count = samples.size();
  st.mean_ns = static_cast<double>(sum) / static_cast<double>(samples.size());
  st.p50_ns = percentile_sorted(samples, 0.50);
  st.p95_ns = percentile_sorted(samples, 0.95);
  st.p99_ns = percentile_sorted(samples, 0.99);
  st.max_ns = samples.back();
  return st;
}

void refresh_manual_telemetry(SessionState& s) {
  const std::size_t total_events =
      s.manual_add_samples.size() + s.manual_cancel_samples.size();
  if (total_events == 0) {
    s.last_replay = ReplaySummary{};
    return;
  }
  const std::int64_t total_ns =
      std::accumulate(s.manual_add_samples.begin(), s.manual_add_samples.end(),
                      std::int64_t{0}) +
      std::accumulate(s.manual_cancel_samples.begin(),
                      s.manual_cancel_samples.end(), std::int64_t{0});

  ReplaySummary summary;
  summary.has_data = true;
  summary.is_manual = true;
  summary.total_events = total_events;
  summary.cancel_pct = static_cast<int>(
      (s.manual_cancel_samples.size() * 100) / total_events);
  summary.total_trades = s.manual_trades_count;
  summary.cancel_ok = s.manual_cancel_ok;
  summary.cancel_miss = s.manual_cancel_miss;
  summary.wall_ms = static_cast<double>(total_ns) / 1'000'000.0;
  summary.throughput_ops =
      total_ns > 0
          ? (static_cast<double>(total_events) * 1'000'000'000.0) /
                static_cast<double>(total_ns)
          : 0.0;
  summary.add_stats = compute_stats(s.manual_add_samples);
  summary.cancel_stats = compute_stats(s.manual_cancel_samples);
  s.last_replay = std::move(summary);
}

std::optional<std::int64_t> json_get_int(std::string_view body,
                                         std::string_view key) {
  const std::string pattern = "\"" + std::string(key) + "\"";
  std::size_t pos = body.find(pattern);
  if (pos == std::string_view::npos) return std::nullopt;
  pos = body.find(':', pos + pattern.size());
  if (pos == std::string_view::npos) return std::nullopt;
  ++pos;
  while (pos < body.size() && (body[pos] == ' ' || body[pos] == '\t')) ++pos;
  if (pos >= body.size()) return std::nullopt;

  bool neg = false;
  if (body[pos] == '-') {
    neg = true;
    ++pos;
  }
  if (pos >= body.size() || body[pos] < '0' || body[pos] > '9') {
    return std::nullopt;
  }
  std::int64_t val = 0;
  int digits = 0;
  while (pos < body.size() && body[pos] >= '0' && body[pos] <= '9') {
    if (++digits > 15) return std::nullopt;
    val = val * 10 + (body[pos] - '0');
    ++pos;
  }
  return neg ? -val : val;
}

std::optional<bool> json_get_bool(std::string_view body, std::string_view key) {
  const std::string pattern = "\"" + std::string(key) + "\"";
  std::size_t pos = body.find(pattern);
  if (pos == std::string_view::npos) return std::nullopt;
  pos = body.find(':', pos + pattern.size());
  if (pos == std::string_view::npos) return std::nullopt;
  ++pos;
  while (pos < body.size() && (body[pos] == ' ' || body[pos] == '\t')) ++pos;
  if (body.substr(pos).starts_with("true")) return true;
  if (body.substr(pos).starts_with("false")) return false;
  return std::nullopt;
}

ReplaySummary execute_mock_replay(
    OrderBookV1& book, const bookreplay::MockPools& pools,
    const bookreplay::ReplayRequestPolicy& policy, bookreplay::ServerMode mode,
    std::deque<TradeRecord>* recent_trades, std::uint64_t& next_trade_seq,
    std::size_t& total_orders_submitted, std::size_t& total_trades_executed) {
  const auto& pool = bookreplay::select_mock_pool(pools, policy, mode);
  const std::size_t count = std::min(policy.events, pool.size());

  book.reset();
  if (recent_trades != nullptr) recent_trades->clear();
  next_trade_seq = 1;
  total_orders_submitted = 0;
  total_trades_executed = 0;

  std::vector<std::int64_t> add_ns;
  std::vector<std::int64_t> cancel_ns;
  add_ns.reserve(count);
  cancel_ns.reserve(policy.max_cancels);

  std::size_t trades_count = 0;
  std::size_t cancel_ok = 0;
  std::size_t cancel_miss = 0;
  std::size_t cancels_executed = 0;

  const auto wall_start = std::chrono::steady_clock::now();
  for (std::size_t i = 0; i < count; ++i) {
    const auto& ev = pool[i];
    const bool allow_cancel =
        ev.is_cancel && policy.cancel_pct > 0 &&
        cancels_executed < policy.max_cancels &&
        (cancels_executed + 1) * 100 <=
            (i + 1) * static_cast<std::size_t>(policy.cancel_pct);

    if (!ev.is_cancel || !allow_cancel) {
      bookreplay::PersonalOrder order =
          ev.is_cancel ? pools.match_500k[i].order : ev.order;
      if (ev.is_cancel) {
        order.order_id = 10'000'000ULL + i;
      }

      const auto t0 = std::chrono::steady_clock::now();
      auto trades = book.add_order(order);
      const auto t1 = std::chrono::steady_clock::now();

      add_ns.push_back(
          std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
      ++total_orders_submitted;
      trades_count += trades.size();
      total_trades_executed += trades.size();
      if (recent_trades != nullptr) {
        for (const auto& tr : trades) {
          recent_trades->push_front({next_trade_seq++, tr.trade_price,
                                     tr.trade_qty, order.is_buy});
          if (recent_trades->size() > kMaxRecentTrades) {
            recent_trades->pop_back();
          }
        }
      }
    } else {
      const auto t0 = std::chrono::steady_clock::now();
      const bool ok = book.cancel_order(ev.cancel_id);
      const auto t1 = std::chrono::steady_clock::now();

      cancel_ns.push_back(
          std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
      ++cancels_executed;
      if (ok) ++cancel_ok;
      else ++cancel_miss;
    }
  }
  const auto wall_end = std::chrono::steady_clock::now();
  const double wall_sec =
      std::chrono::duration<double>(wall_end - wall_start).count();

  ReplaySummary summary;
  summary.has_data = true;
  summary.clamped = policy.clamped;
  summary.total_events = count;
  summary.cancel_pct = policy.cancel_pct;
  summary.total_trades = trades_count;
  summary.cancel_ok = cancel_ok;
  summary.cancel_miss = cancel_miss;
  summary.wall_ms = wall_sec * 1000.0;
  summary.throughput_ops =
      wall_sec > 0.0 ? static_cast<double>(count) / wall_sec : 0.0;
  summary.add_stats = compute_stats(std::move(add_ns));
  summary.cancel_stats = compute_stats(std::move(cancel_ns));
  return summary;
}

EngineBaseline run_startup_baseline(const bookreplay::MockPools& pools,
                                    bookreplay::ServerMode mode) {
  EngineBaseline base;
  {
    OrderBookV1 book;
    std::uint64_t seq = 1;
    std::size_t orders = 0;
    std::size_t trades = 0;
    const auto p = bookreplay::normalize_replay_request(500'000, 0, mode);
    base.match_500k = execute_mock_replay(book, pools, p, mode, nullptr, seq,
                                          orders, trades);
  }
  {
    OrderBookV1 book;
    std::uint64_t seq = 1;
    std::size_t orders = 0;
    std::size_t trades = 0;
    const auto p = bookreplay::normalize_replay_request(50'000, 25, mode);
    base.mixed_100k = execute_mock_replay(book, pools, p, mode, nullptr, seq,
                                          orders, trades);
  }
  return base;
}

std::string serialize_stats(const LatencyStats& st) {
  std::ostringstream os;
  os << std::fixed << std::setprecision(1);
  os << "{\"count\":" << st.count << ",\"mean_ns\":" << st.mean_ns
     << ",\"p50_ns\":" << st.p50_ns << ",\"p95_ns\":" << st.p95_ns
     << ",\"p99_ns\":" << st.p99_ns << ",\"max_ns\":" << st.max_ns
     << ",\"hist\":[";
  for (std::size_t i = 0; i < st.hist.size(); ++i) {
    if (i > 0) os << ",";
    os << st.hist[i];
  }
  os << "]}";
  return os.str();
}

std::string serialize_replay_summary(const ReplaySummary& r) {
  std::ostringstream os;
  os << std::fixed << std::setprecision(1);
  os << "{\"total_events\":" << r.total_events
     << ",\"is_manual\":" << (r.is_manual ? "true" : "false")
     << ",\"cancel_pct\":" << r.cancel_pct
     << ",\"clamped\":" << (r.clamped ? "true" : "false")
     << ",\"total_trades\":" << r.total_trades
     << ",\"cancel_ok\":" << r.cancel_ok
     << ",\"cancel_miss\":" << r.cancel_miss
     << ",\"wall_ms\":" << r.wall_ms
     << ",\"throughput_ops\":" << std::setprecision(0) << r.throughput_ops
     << ",\"add\":" << serialize_stats(r.add_stats)
     << ",\"cancel\":" << serialize_stats(r.cancel_stats) << "}";
  return os.str();
}

std::string serialize_snapshot(SessionState& s, bookreplay::ServerMode mode,
                               const EngineBaseline& baseline) {
  const auto bids = s.book.top_bids(12);
  const auto asks = s.book.top_asks(12);
  const auto orders = s.book.active_orders(30);
  const auto best_bid = s.book.best_bid();
  const auto best_ask = s.book.best_ask();
  const char* mode_str =
      (mode == bookreplay::ServerMode::Prod) ? "prod" : "dev";

  std::ostringstream os;
  os << std::fixed << std::setprecision(1);
  os << "{";
  os << "\"mode\":\"" << mode_str << "\"";
  os << ",\"limits\":{\"max_events\":" << bookreplay::kMaxReplayEvents
     << ",\"large_threshold\":" << bookreplay::kProdSmallThreshold
     << ",\"large_max_cancel_pct\":" << bookreplay::kProdLargeMaxCancelPct
     << ",\"small_max_cancel_pct\":" << bookreplay::kProdSmallMaxCancelPct
     << ",\"small_max_cancels\":" << bookreplay::kProdSmallMaxCancels
     << ",\"monthly_budget_usd\":10}";

  os << ",\"engine_baseline\":{\"match_500k\":"
     << serialize_replay_summary(baseline.match_500k)
     << ",\"mixed_50k\":" << serialize_replay_summary(baseline.mixed_100k)
     << "}";

  os << ",\"best_bid\":";
  if (best_bid) os << *best_bid;
  else os << "null";

  os << ",\"best_ask\":";
  if (best_ask) os << *best_ask;
  else os << "null";

  os << ",\"spread\":";
  if (best_bid && best_ask) os << (*best_ask - *best_bid);
  else os << "null";

  os << ",\"bid_levels\":" << s.book.bid_level_count()
     << ",\"ask_levels\":" << s.book.ask_level_count()
     << ",\"total_orders\":" << s.total_orders_submitted
     << ",\"total_trades\":" << s.total_trades_executed
     << ",\"last_add_ns\":" << s.last_add_ns
     << ",\"last_cancel_ns\":" << s.last_cancel_ns;

  os << ",\"bids\":[";
  for (std::size_t i = 0; i < bids.size(); ++i) {
    if (i > 0) os << ",";
    os << "{\"price\":" << bids[i].price
       << ",\"qty\":" << bids[i].total_qty
       << ",\"orders\":" << bids[i].order_count << "}";
  }
  os << "]";

  os << ",\"asks\":[";
  for (std::size_t i = 0; i < asks.size(); ++i) {
    if (i > 0) os << ",";
    os << "{\"price\":" << asks[i].price
       << ",\"qty\":" << asks[i].total_qty
       << ",\"orders\":" << asks[i].order_count << "}";
  }
  os << "]";

  os << ",\"active_orders\":[";
  for (std::size_t i = 0; i < orders.size(); ++i) {
    if (i > 0) os << ",";
    os << "{\"order_id\":" << orders[i].order_id
       << ",\"price\":" << orders[i].price
       << ",\"qty\":" << orders[i].qty
       << ",\"is_buy\":" << (orders[i].is_buy ? "true" : "false") << "}";
  }
  os << "]";

  os << ",\"recent_trades\":[";
  for (std::size_t i = 0; i < s.recent_trades.size(); ++i) {
    if (i > 0) os << ",";
    const auto& tr = s.recent_trades[i];
    os << "{\"seq\":" << tr.seq << ",\"price\":" << tr.price
       << ",\"qty\":" << tr.qty
       << ",\"is_buy\":" << (tr.aggressor_is_buy ? "true" : "false") << "}";
  }
  os << "]";

  os << ",\"replay\":";
  if (!s.last_replay.has_data) {
    os << "null";
  } else {
    os << serialize_replay_summary(s.last_replay);
  }

  os << "}";
  return os.str();
}

std::optional<std::string> read_file(const std::string& path) {
  std::ifstream ifs(path, std::ios::binary);
  if (!ifs) return std::nullopt;
  std::ostringstream ss;
  ss << ifs.rdbuf();
  return ss.str();
}

std::string http_response(int status_code, const char* status_text,
                          const char* content_type, const std::string& body,
                          const std::string& extra_headers = "") {
  std::ostringstream os;
  os << "HTTP/1.1 " << status_code << " " << status_text << "\r\n"
     << "Content-Type: " << content_type << "\r\n"
     << "Content-Length: " << body.size() << "\r\n"
     << "X-Content-Type-Options: nosniff\r\n"
     << "Access-Control-Allow-Origin: *\r\n"
     << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
     << "Access-Control-Allow-Headers: Content-Type, X-Session-Id\r\n"
     << extra_headers << "Connection: close\r\n\r\n"
     << body;
  return os.str();
}

bool send_all(int fd, const std::string& data) {
  std::size_t sent = 0;
  while (sent < data.size()) {
    const ssize_t n = ::send(fd, data.data() + sent, data.size() - sent, 0);
    if (n <= 0) return false;
    sent += static_cast<std::size_t>(n);
  }
  return true;
}

struct HttpReadResult {
  std::string raw;
  bool too_large = false;
};

HttpReadResult read_http_request(int fd) {
  HttpReadResult res;
  res.raw.reserve(4096);
  char buf[4096];
  std::size_t header_end = std::string::npos;
  std::size_t content_length = 0;

  while (true) {
    const ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
    if (n <= 0) break;
    res.raw.append(buf, static_cast<std::size_t>(n));
    if (res.raw.size() > kMaxHttpBytes) {
      res.too_large = true;
      break;
    }

    if (header_end == std::string::npos) {
      header_end = res.raw.find("\r\n\r\n");
      if (header_end != std::string::npos) {
        const std::string_view headers(res.raw.data(), header_end);
        std::string lower(headers);
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) {
                         return static_cast<char>(std::tolower(c));
                       });
        const std::size_t cl = lower.find("\r\ncontent-length:");
        const std::size_t cl_pos =
            (cl != std::string::npos)
                ? cl + 2
                : (lower.starts_with("content-length:") ? 0 : std::string::npos);
        if (cl_pos != std::string::npos) {
          std::size_t p = cl_pos + 15;
          while (p < lower.size() && lower[p] == ' ') ++p;
          content_length = static_cast<std::size_t>(
              std::strtoull(lower.c_str() + p, nullptr, 10));
          if (content_length > kMaxHttpBytes) {
            res.too_large = true;
            break;
          }
        }
      }
    }
    if (header_end != std::string::npos &&
        res.raw.size() >= header_end + 4 + content_length) {
      break;
    }
  }
  return res;
}

std::string extract_header(std::string_view headers,
                           std::string_view target_lower) {
  std::size_t start = 0;
  while (start < headers.size()) {
    std::size_t end = headers.find("\r\n", start);
    if (end == std::string_view::npos) end = headers.size();
    const std::string_view line = headers.substr(start, end - start);
    const std::size_t colon = line.find(':');
    if (colon != std::string_view::npos) {
      std::string name(line.substr(0, colon));
      std::transform(name.begin(), name.end(), name.begin(),
                     [](unsigned char c) {
                       return static_cast<char>(std::tolower(c));
                     });
      if (name == target_lower) {
        std::size_t v = colon + 1;
        while (v < line.size() && line[v] == ' ') ++v;
        return std::string(line.substr(v));
      }
    }
    start = end + 2;
  }
  return "";
}

} // namespace

int main() {
  std::signal(SIGPIPE, SIG_IGN);
  struct sigaction sa {};
  sa.sa_handler = handle_shutdown_signal;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  ::sigaction(SIGINT, &sa, nullptr);
  ::sigaction(SIGTERM, &sa, nullptr);

  const bookreplay::ServerMode mode =
      bookreplay::parse_server_mode(std::getenv("BOOKREPLAY_MODE"));
  const char* mode_str =
      (mode == bookreplay::ServerMode::Prod) ? "prod" : "dev";

  int port = 8080;
  if (const char* env_port = std::getenv("PORT")) {
    const int parsed = std::atoi(env_port);
    if (parsed > 0 && parsed < 65536) port = parsed;
  }

  std::string frontend_dir = "frontend";
  if (const char* env_dir = std::getenv("FRONTEND_DIR")) {
    frontend_dir = env_dir;
  }

  std::cout << "Initializing 500K mock pools (mode=" << mode_str << ")...\n"
            << std::flush;
  const bookreplay::MockPools mock_pools = bookreplay::build_mock_pools(mode);
  const EngineBaseline baseline = run_startup_baseline(mock_pools, mode);
  std::cout << "Baseline ready: 500K Match="
            << static_cast<std::size_t>(baseline.match_500k.throughput_ops)
            << " ops/sec | 50K Mixed="
            << static_cast<std::size_t>(baseline.mixed_100k.throughput_ops)
            << " ops/sec\n"
            << std::flush;

  const int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) {
    std::cerr << "Failed to create socket\n";
    return 1;
  }

  int opt = 1;
  ::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(static_cast<uint16_t>(port));

  if (::bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    std::cerr << "Failed to bind port " << port << "\n";
    ::close(server_fd);
    return 1;
  }

  if (::listen(server_fd, 64) < 0) {
    std::cerr << "Failed to listen\n";
    ::close(server_fd);
    return 1;
  }

  std::cout << "BookReplay C++20 Server listening on http://localhost:" << port
            << " (mode=" << mode_str << ", frontend=" << frontend_dir << ")\n"
            << std::flush;

  std::unordered_map<std::string, SessionState> sessions;
  std::unordered_map<std::string, std::chrono::steady_clock::time_point>
      replay_cooldown_by_ip;
  bookreplay::SlidingWindowLimiter global_replay_limiter(
      20, std::chrono::seconds(60));

  while (g_running) {
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    const int client_fd = ::accept(
        server_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
    if (client_fd < 0) {
      if (errno == EINTR) continue;
      break;
    }
    char peer_buf[INET_ADDRSTRLEN] = {};
    const char* peer_ok =
        ::inet_ntop(AF_INET, &client_addr.sin_addr, peer_buf, sizeof(peer_buf));
    const std::string peer_ip = peer_ok ? peer_buf : "local";

    timeval tv{3, 0};
    ::setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    const HttpReadResult read_res = read_http_request(client_fd);
    if (read_res.too_large) {
      send_all(client_fd,
               http_response(413, "Payload Too Large", "application/json",
                             "{\"error\":\"Request exceeds 16KB limit\"}"));
      ::close(client_fd);
      continue;
    }

    const std::string& raw = read_res.raw;
    const std::size_t header_end = raw.find("\r\n\r\n");
    if (header_end == std::string::npos) {
      ::close(client_fd);
      continue;
    }

    const std::string_view headers(raw.data(), header_end);
    const std::string_view body(raw.data() + header_end + 4,
                                raw.size() - (header_end + 4));

    const std::size_t line_end = headers.find("\r\n");
    const std::string_view req_line = headers.substr(0, line_end);
    const std::size_t sp1 = req_line.find(' ');
    const std::size_t sp2 =
        (sp1 == std::string_view::npos) ? std::string_view::npos
                                        : req_line.find(' ', sp1 + 1);
    if (sp1 == std::string_view::npos || sp2 == std::string_view::npos) {
      ::close(client_fd);
      continue;
    }

    const std::string_view method = req_line.substr(0, sp1);
    const std::string_view full_path = req_line.substr(sp1 + 1, sp2 - sp1 - 1);
    const std::size_t qpos = full_path.find('?');
    const std::string_view path =
        (qpos == std::string_view::npos) ? full_path : full_path.substr(0, qpos);

    const std::string sid =
        bookreplay::sanitize_session_id(extract_header(headers, "x-session-id"));
    const std::string client_ip = bookreplay::extract_client_ip(
        extract_header(headers, "x-forwarded-for"), peer_ip);

    std::string resp;
    if (method == "OPTIONS") {
      resp = http_response(204, "No Content", "text/plain", "");
    } else if (method == "GET" && path == "/healthz") {
      resp = http_response(200, "OK", "application/json",
                           std::string("{\"status\":\"ok\",\"mode\":\"") +
                               mode_str + "\"}");
    } else if (method == "GET" && (path == "/" || path == "/index.html")) {
      auto html = read_file(frontend_dir + "/index.html");
      resp = html ? http_response(200, "OK", "text/html; charset=utf-8", *html)
                  : http_response(404, "Not Found", "text/plain",
                                  "index.html not found");
    } else if (method == "GET" && path == "/styles.css") {
      auto css = read_file(frontend_dir + "/styles.css");
      resp = css ? http_response(200, "OK", "text/css; charset=utf-8", *css)
                 : http_response(404, "Not Found", "text/plain",
                                 "styles.css not found");
    } else if (method == "GET" && path == "/app.js") {
      auto js = read_file(frontend_dir + "/app.js");
      resp = js ? http_response(200, "OK",
                                "application/javascript; charset=utf-8", *js)
                : http_response(404, "Not Found", "text/plain",
                                "app.js not found");
    } else if (method == "GET" && path == "/api/snapshot") {
      auto& s = get_session(sessions, sid, client_ip, mode);
      resp = http_response(200, "OK", "application/json",
                           serialize_snapshot(s, mode, baseline));
    } else if (method == "POST" && path == "/api/order") {
      auto& s = get_session(sessions, sid, client_ip, mode);
      const auto now = std::chrono::steady_clock::now();
      if (mode == bookreplay::ServerMode::Prod && !s.write_limiter.allow(now)) {
        resp = http_response(
            429, "Too Many Requests", "application/json",
            "{\"error\":\"Rate limit exceeded (60 ops / 10s)\"}",
            "Retry-After: 2\r\n");
      } else if (mode == bookreplay::ServerMode::Prod &&
                 s.manual_orders_since_reset >= kMaxManualOrdersPerReset) {
        resp = http_response(
            429, "Too Many Requests", "application/json",
            "{\"error\":\"Manual order cap reached (5,000). Please reset the book.\"}",
            "Retry-After: 2\r\n");
      } else {
        const auto price = json_get_int(body, "price");
        const auto qty = json_get_int(body, "qty");
        const auto is_buy = json_get_bool(body, "is_buy");

        if (!price || !qty || !is_buy ||
            !bookreplay::is_valid_order_input(*price, *qty)) {
          resp = http_response(
              400, "Bad Request", "application/json",
              "{\"error\":\"Invalid price (1..1e8), qty (1..1e6), or is_buy\"}");
        } else {
          const std::uint64_t oid = s.next_order_id++;
          bookreplay::PersonalOrder o{*price, oid,
                                      static_cast<std::int32_t>(*qty), *is_buy};
          const auto t0 = std::chrono::steady_clock::now();
          auto trades = s.book.add_order(o);
          const auto t1 = std::chrono::steady_clock::now();
          const auto elapsed_ns =
              std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0)
                  .count();

          s.last_add_ns = elapsed_ns;
          ++s.total_orders_submitted;
          ++s.manual_orders_since_reset;
          s.total_trades_executed += trades.size();
          if (s.manual_add_samples.size() < kMaxManualOrdersPerReset) {
            s.manual_add_samples.push_back(elapsed_ns);
          }
          s.manual_trades_count += trades.size();
          refresh_manual_telemetry(s);
          for (const auto& tr : trades) {
            s.recent_trades.push_front(
                {s.next_trade_seq++, tr.trade_price, tr.trade_qty, *is_buy});
            if (s.recent_trades.size() > kMaxRecentTrades) {
              s.recent_trades.pop_back();
            }
          }

          std::ostringstream os;
          os << "{\"order_id\":" << oid << ",\"elapsed_ns\":" << elapsed_ns
             << ",\"trades_count\":" << trades.size()
             << ",\"snapshot\":" << serialize_snapshot(s, mode, baseline)
             << "}";
          resp = http_response(200, "OK", "application/json", os.str());
        }
      }
    } else if (method == "POST" && path == "/api/cancel") {
      auto& s = get_session(sessions, sid, client_ip, mode);
      const auto now = std::chrono::steady_clock::now();
      if (mode == bookreplay::ServerMode::Prod && !s.write_limiter.allow(now)) {
        resp = http_response(
            429, "Too Many Requests", "application/json",
            "{\"error\":\"Rate limit exceeded (60 ops / 10s)\"}",
            "Retry-After: 2\r\n");
      } else {
        const auto oid = json_get_int(body, "order_id");
        if (!oid || *oid <= 0) {
          resp = http_response(400, "Bad Request", "application/json",
                               "{\"error\":\"Invalid order_id\"}");
        } else {
          const auto t0 = std::chrono::steady_clock::now();
          const bool ok = s.book.cancel_order(static_cast<std::uint64_t>(*oid));
          const auto t1 = std::chrono::steady_clock::now();
          const auto elapsed_ns =
              std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0)
                  .count();
          s.last_cancel_ns = elapsed_ns;
          if (s.manual_cancel_samples.size() < kMaxManualOrdersPerReset) {
            s.manual_cancel_samples.push_back(elapsed_ns);
          }
          if (ok) ++s.manual_cancel_ok;
          else ++s.manual_cancel_miss;
          refresh_manual_telemetry(s);

          std::ostringstream os;
          os << "{\"cancelled\":" << (ok ? "true" : "false")
             << ",\"elapsed_ns\":" << elapsed_ns
             << ",\"snapshot\":" << serialize_snapshot(s, mode, baseline) << "}";
          resp = http_response(200, "OK", "application/json", os.str());
        }
      }
    } else if (method == "POST" && path == "/api/replay") {
      auto& s = get_session(sessions, sid, client_ip, mode);
      const auto now = std::chrono::steady_clock::now();
      auto ip_cd_it = replay_cooldown_by_ip.find(client_ip);
      const bool ip_cooldown =
          ip_cd_it != replay_cooldown_by_ip.end() &&
          (now - ip_cd_it->second) < kReplaySessionCooldown;
      const bool session_cooldown =
          s.last_replay_at.time_since_epoch().count() > 0 &&
          (now - s.last_replay_at) < kReplaySessionCooldown;

      if (mode == bookreplay::ServerMode::Prod &&
          (session_cooldown || ip_cooldown || !global_replay_limiter.allow(now))) {
        resp = http_response(
            429, "Too Many Requests", "application/json",
            "{\"code\":\"REPLAY_COOLDOWN\",\"error\":\"Replay cooldown active. Please wait a moment.\"}",
            "Retry-After: 2\r\n");
      } else {
        const auto raw_events = json_get_int(body, "events").value_or(50'000);
        const auto raw_cancel = json_get_int(body, "cancel_pct").value_or(0);
        const auto policy =
            bookreplay::normalize_replay_request(raw_events, raw_cancel, mode);

        s.last_replay_at = now;
        if (replay_cooldown_by_ip.size() > 256) replay_cooldown_by_ip.clear();
        replay_cooldown_by_ip[client_ip] = now;
        reset_manual_telemetry(s);
        s.last_replay = execute_mock_replay(
            s.book, mock_pools, policy, mode, &s.recent_trades,
            s.next_trade_seq, s.total_orders_submitted,
            s.total_trades_executed);
        s.next_order_id = policy.events + 1;

        resp = http_response(200, "OK", "application/json",
                             serialize_snapshot(s, mode, baseline));
      }
    } else if (method == "POST" && path == "/api/reset") {
      auto& s = get_session(sessions, sid, client_ip, mode);
      const auto now = std::chrono::steady_clock::now();
      if (mode == bookreplay::ServerMode::Prod && !s.write_limiter.allow(now)) {
        resp = http_response(
            429, "Too Many Requests", "application/json",
            "{\"error\":\"Rate limit exceeded (60 ops / 10s)\"}",
            "Retry-After: 2\r\n");
      } else {
        const bool seed = json_get_bool(body, "seed_book").value_or(true);
        if (seed) {
          seed_initial_book(s);
        } else {
          s.book = OrderBookV1{};
          s.recent_trades.clear();
          s.next_order_id = 1;
          s.next_trade_seq = 1;
          s.total_orders_submitted = 0;
          s.total_trades_executed = 0;
          reset_manual_telemetry(s);
          s.last_add_ns = 0;
          s.last_cancel_ns = 0;
        }
        s.last_replay = ReplaySummary{};
        resp = http_response(200, "OK", "application/json",
                             serialize_snapshot(s, mode, baseline));
      }
    } else {
      resp = http_response(404, "Not Found", "application/json",
                           "{\"error\":\"Not found\"}");
    }

    send_all(client_fd, resp);
    ::close(client_fd);
  }

  ::close(server_fd);
  return 0;
}
