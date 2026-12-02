#include "../include/PrototypeEngine.hpp"
#include <map>
#include <optional>

// returning struct order from buyers
OrderBookV1::Orders* OrderBookV1::best_bid_order() {
  if (bids_.empty()) return nullptr;
  return &bids_.begin()->second;
}

// returning price from buyers (highest bid etc highest price)
const std::optional<int64_t> OrderBookV1::best_bid() {
  Orders* best = best_bid_order();
  if (best == nullptr) return std::nullopt;
  return best->price;
}

// returning struct order from sellers
OrderBookV1::Orders* OrderBookV1::best_ask_order() {
  if (asks_.empty()) return nullptr;
  return &asks_.begin()->second;
}

// returning price from sellers (highest ask etc chepest price)
const std::optional<int64_t> OrderBookV1::best_ask() {
  Orders* best = best_ask_order();
  if (best == nullptr) return std::nullopt;
  return best->price;
}

// matching algo that runs before the order
// return null -> order going to orderlist
// return order -> trades right away
OrderBookV1::Orders*
OrderBookV1::best_match_orders(const bookreplay::PersonalOrder& current_order) {
  if (current_order.is_buy) {
    Orders* best_ask = best_ask_order(); // from sellers
    if (best_ask == nullptr || current_order.price < best_ask->price) {
      return nullptr;
    }
    return best_ask;
  }

  Orders* best_bid = best_bid_order(); // from buyers
  if (best_bid == nullptr || best_bid->price < current_order.price) {
    return nullptr;
  }
  return best_bid;
}

std::vector<bookreplay::Trade>
OrderBookV1::add_order(bookreplay::PersonalOrder& current_order) {
  std::vector<bookreplay::Trade> trade_result;
  OrderBookV1::Orders* matched_order = best_match_orders(
      static_cast<const bookreplay::PersonalOrder&>(current_order));
  // when there is matched order already placed in asks_ or bids_
  while (current_order.qty != 0 && matched_order != nullptr) {
    // When current order's quantity is bigger than
    std::int32_t remaining_qty = matched_order->total_qty - current_order.qty;

    matched_order->total_qty = remaining_qty;
    // later need to make sys for returning trade_results to the opposite side
    if (remaining_qty == 0) {
      matched_order->order_list.clear();
      if (current_order.is_buy) {
        bids_.erase(bids_.begin());
        continue;
      }
      asks_.erase(asks_.begin());
    }

    bookreplay::Trade result = {current_order.price, remaining_qty};
    trade_result.push_back(result);

    matched_order = best_match_orders(
        static_cast<const bookreplay::PersonalOrder&>(current_order));
  }

  // when there is no matched order to finish trade right away
  Orders orders = {
      current_order.price,
      current_order.qty,
  };
  return trade_result;
}