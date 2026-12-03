#include "../include/PrototypeEngine.hpp"
#include <deque>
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
OrderBookV1::best_match_orders(bookreplay::PersonalOrder& current_order) {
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
  OrderBookV1::Orders* matched_order = best_match_orders(current_order);
  // when there is matched order already placed in asks_ or bids_
  while (current_order.qty > 0 && matched_order != nullptr) {
    // stat calculating the trade
    std::int32_t remaining_qty = matched_order->total_qty - current_order.qty;
    std::int32_t traded_qty = 0;

    if (remaining_qty <= 0) {
      traded_qty = matched_order->total_qty;
      matched_order->total_qty = 0;
      matched_order->order_queue.clear();
    } else {
      traded_qty = current_order.qty;
      matched_order->total_qty = remaining_qty;
    }

    current_order.qty -= traded_qty;
    bookreplay::Trade result = {matched_order->price, traded_qty};
    trade_result.push_back(result);
    // queue update needed -> later update to banck account tacking.
    std::int32_t left = traded_qty;
    while (left > 0 && !matched_order->order_queue.empty()) {
      auto& front_order =
          matched_order->order_queue.front(); // 참조(&)로 직접 수정!
      if (left < front_order.qty) {
        front_order.qty -= left;
        left = 0;
      } else {
        left -= front_order.qty;
        matched_order->order_queue.pop_front();
      }
    }
    if (current_order.is_buy && remaining_qty <= 0) {
      asks_.erase(asks_.begin());
    } else if (!current_order.is_buy && remaining_qty <= 0) {
      bids_.erase(bids_.begin());
    }

    if (current_order.qty <= 0) return trade_result;

    matched_order = best_match_orders(current_order);
  }
  if (current_order.is_buy) {
    auto& level = bids_[current_order.price];
    level.price = current_order.price;
    level.total_qty += current_order.qty;
    level.order_queue.push_back(current_order);
  } else {
    auto& level = asks_[current_order.price];
    level.price = current_order.price;
    level.total_qty += current_order.qty;
    level.order_queue.push_back(current_order);
  }
  return trade_result;
}