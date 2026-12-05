#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <vector>

namespace bookreplay {
struct Trade {
  std::int64_t trade_price;
  std::int32_t trade_qty;
};
struct PersonalOrder {
  std::int64_t price;     // 8 byte
  std::uint64_t order_id; // 8 byte
  std::int32_t qty;       // 4 byte
  bool is_buy;            // 1 byte
};
struct PriceLevelSnapshot {
  std::int64_t price;
  std::int32_t total_qty;
  std::size_t order_count;
};
} // namespace bookreplay

class OrderBookV1 {
public:
  bool cancel_order(std::uint64_t order_id);
  const std::optional<int64_t> best_bid();
  const std::optional<std::int64_t> best_ask();
  std::vector<bookreplay::Trade>
  add_order(const bookreplay::PersonalOrder& order);

  // Read-only UI / telemetry inspection helpers (non-invasive to core engine)
  std::vector<bookreplay::PriceLevelSnapshot>
  top_bids(std::size_t depth = 12) const;
  std::vector<bookreplay::PriceLevelSnapshot>
  top_asks(std::size_t depth = 12) const;
  std::vector<bookreplay::PersonalOrder>
  active_orders(std::size_t max_count = 30) const;
  std::size_t bid_level_count() const;
  std::size_t ask_level_count() const;
  void reset();

private:
  struct Orders {
    std::int64_t price;
    std::int32_t total_qty;
    std::deque<bookreplay::PersonalOrder> order_queue;
  };

  std::map<std::int64_t, Orders, std::greater<std::int64_t>> bids_; // buyers
  std::map<std::int64_t, Orders> asks_;                             // sellers
  std::vector<bookreplay::Trade> trade_book_;
  std::vector<bookreplay::PersonalOrder> order_history;
  // add_order's helper functions
  Orders* best_bid_order();
  Orders* best_ask_order();
  Orders* best_match_orders(bookreplay::PersonalOrder& current_order);
  void empty_order_queue(Orders& order, std::int32_t left);
  void add_to_bids_or_asks(const bookreplay::PersonalOrder& order);
};