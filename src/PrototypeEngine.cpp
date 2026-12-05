#include "../include/PrototypeEngine.hpp"
#include <cstdint>
#include <deque>
#include <map>
#include <optional>

namespace {}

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

void OrderBookV1::empty_order_queue(OrderBookV1::Orders& order,
                                    std::int32_t left) {
  while (left > 0 && !order.order_queue.empty()) {
    auto& front_order = order.order_queue.front();
    if (left < front_order.qty) {
      front_order.qty -= left;
      left = 0;
    } else {
      left -= front_order.qty;
      order.order_queue.pop_front();
    }
  }
}

void OrderBookV1::add_to_bids_or_asks(const bookreplay::PersonalOrder& order) {
  if (order.is_buy) {
    auto& level = bids_[order.price];
    level.price = order.price;
    level.total_qty += order.qty;
    level.order_queue.push_back(order);
  } else {
    auto& level = asks_[order.price];
    level.price = order.price;
    level.total_qty += order.qty;
    level.order_queue.push_back(order);
  }
}

std::vector<bookreplay::Trade>
OrderBookV1::add_order(const bookreplay::PersonalOrder& order) {
  // guard on the first line.
  if (order.qty <= 0) return {};
  std::vector<bookreplay::Trade> trade_result;
  bookreplay::PersonalOrder current_order = order;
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

    // later update to banck account tacking.
    empty_order_queue(*matched_order, traded_qty);

    if (current_order.is_buy && remaining_qty <= 0) {
      asks_.erase(asks_.begin());
    } else if (!current_order.is_buy && remaining_qty <= 0) {
      bids_.erase(bids_.begin());
    }

    matched_order = best_match_orders(current_order);
  }

  // when there is no current order to cut right away add to the order books
  if (current_order.qty <= 0) return trade_result;
  add_to_bids_or_asks(current_order);
  order_history.push_back(current_order);
  return trade_result;
}

// cancel oder'
//  -> order_id to order -> order cancel
bool OrderBookV1::cancel_order(std::uint64_t order_id) {
  std::optional<bookreplay::PersonalOrder> current_order;
  // order foinding from the history
  for (const auto& order : order_history) {
    if (order.order_id == order_id) {
      current_order = order;
      break;
    }
    current_order = std::nullopt;
  }
  if (current_order == std::nullopt) return false;
  // logic of finding whether its bids_ or asks_
  Orders* level = nullptr;
  if (current_order->is_buy) {
    auto it = bids_.find(current_order->price);
    if (it == bids_.end()) return false;
    level = &it->second;
  } else {
    auto it = asks_.find(current_order->price);
    if (it == asks_.end()) return false;
    level = &it->second;
  }

  // traversing the bids or asks from the upper condition logic
  auto& order_queue = level->order_queue;
  std::int32_t counter = 0;
  for (auto& target_order : order_queue) {
    if (target_order.order_id == order_id) {
      level->total_qty -= target_order.qty;
      order_queue.erase(order_queue.begin() + counter);
      if (level->total_qty == 0) {
        if (current_order->is_buy) bids_.erase(level->price);
        else asks_.erase(level->price);
      }
      return true;
    }
    ++counter;
  }
  return false;
}

std::vector<bookreplay::PriceLevelSnapshot>
OrderBookV1::top_bids(std::size_t depth) const {
  std::vector<bookreplay::PriceLevelSnapshot> levels;
  levels.reserve(depth);
  for (const auto& [price, level] : bids_) {
    if (levels.size() >= depth) break;
    levels.push_back(
        {price, level.total_qty, level.order_queue.size()});
  }
  return levels;
}

std::vector<bookreplay::PriceLevelSnapshot>
OrderBookV1::top_asks(std::size_t depth) const {
  std::vector<bookreplay::PriceLevelSnapshot> levels;
  levels.reserve(depth);
  for (const auto& [price, level] : asks_) {
    if (levels.size() >= depth) break;
    levels.push_back(
        {price, level.total_qty, level.order_queue.size()});
  }
  return levels;
}

std::vector<bookreplay::PersonalOrder>
OrderBookV1::active_orders(std::size_t max_count) const {
  std::vector<bookreplay::PersonalOrder> result;
  result.reserve(max_count);
  for (const auto& [price, level] : bids_) {
    (void)price;
    for (const auto& o : level.order_queue) {
      if (result.size() >= max_count) return result;
      result.push_back(o);
    }
  }
  for (const auto& [price, level] : asks_) {
    (void)price;
    for (const auto& o : level.order_queue) {
      if (result.size() >= max_count) return result;
      result.push_back(o);
    }
  }
  return result;
}

std::size_t OrderBookV1::bid_level_count() const { return bids_.size(); }

std::size_t OrderBookV1::ask_level_count() const { return asks_.size(); }

void OrderBookV1::reset() {
  bids_.clear();
  asks_.clear();
  trade_book_.clear();
  order_history.clear();
}