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
} // namespace bookreplay

class OrderBookV1 {
public:
  bool cancel_order(std::uint64_t order_id);
  const std::optional<int64_t> best_bid();
  const std::optional<std::int64_t> best_ask();
  std::vector<bookreplay::Trade>
  add_order(const bookreplay::PersonalOrder& order);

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