#include "../include/PrototypeEngine.hpp"

#include <cstdint>
#include <iostream>
#include <string_view>
#include <vector>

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

void test_empty_book(TestStats& stats) {
  OrderBookV1 book;
  check(stats, !book.best_bid().has_value(), "Empty book has no best_bid");
  check(stats, !book.best_ask().has_value(), "Empty book has no best_ask");
  check(stats, !book.cancel_order(1), "Cancel on empty book returns false");
}

void test_invalid_qty_guard(TestStats& stats) {
  OrderBookV1 book;
  auto t1 = book.add_order({10000, 1, 0, true});
  auto t2 = book.add_order({10000, 2, -5, false});
  check(stats, t1.empty() && t2.empty(), "Zero/negative qty generates no trades");
  check(stats, !book.best_bid().has_value() && !book.best_ask().has_value(),
        "Zero/negative qty orders are not added to book");
}

void test_resting_levels_and_spread(TestStats& stats) {
  OrderBookV1 book;
  book.add_order({9900, 1, 10, true});
  book.add_order({10000, 2, 15, true});
  book.add_order({9800, 3, 20, true});

  book.add_order({10200, 4, 10, false});
  book.add_order({10100, 5, 25, false});
  book.add_order({10300, 6, 30, false});

  check(stats, book.best_bid() == 10000, "Best bid tracks highest buy price");
  check(stats, book.best_ask() == 10100, "Best ask tracks lowest sell price");
}

void test_maker_price_and_partial_fill(TestStats& stats) {
  OrderBookV1 book;
  // Resting sell at 10000 (qty 10)
  auto t0 = book.add_order({10000, 1, 10, false});
  check(stats, t0.empty(), "Initial resting ask produces no trades");

  // Aggressive buy at 10500 (qty 4) -> must execute at maker price 10000
  auto t1 = book.add_order({10500, 2, 4, true});
  check(stats,
        t1.size() == 1 && t1[0].trade_price == 10000 && t1[0].trade_qty == 4,
        "Buy executes at resting ask (maker) price");
  check(stats, book.best_ask() == 10000 && !book.best_bid().has_value(),
        "Partially filled ask stays at 10000; aggressive buy fully filled");

  // Remaining sell qty should be 6; buy 10 at 10000 -> fill 6, rest 4 as bid
  auto t2 = book.add_order({10000, 3, 10, true});
  check(stats,
        t2.size() == 1 && t2[0].trade_price == 10000 && t2[0].trade_qty == 6,
        "Second buy fills exact remaining 6 qty at 10000");
  check(stats, !book.best_ask().has_value() && book.best_bid() == 10000,
        "Exhausted ask level removed; leftover buy rests at 10000");
}

void test_multi_level_sweep(TestStats& stats) {
  OrderBookV1 book;
  book.add_order({10000, 1, 5, false});
  book.add_order({10100, 2, 10, false});
  book.add_order({10200, 3, 20, false});

  // Buy 18 at 10150 -> sweeps 10000 (5) and 10100 (10), rests 3 at 10150
  auto trades = book.add_order({10150, 4, 18, true});
  check(stats,
        trades.size() == 2 && trades[0].trade_price == 10000 &&
            trades[0].trade_qty == 5 && trades[1].trade_price == 10100 &&
            trades[1].trade_qty == 10,
        "Multi-level sweep matches best ask levels in ascending order");
  check(stats, book.best_bid() == 10150 && book.best_ask() == 10200,
        "Remainder rests on bid; uncrossed ask 10200 remains");
}

void test_fifo_and_cancel(TestStats& stats) {
  OrderBookV1 book;
  // Two buys at same price 10000: id 1 (qty 5), id 2 (qty 10)
  book.add_order({10000, 1, 5, true});
  book.add_order({10000, 2, 10, true});
  book.add_order({9900, 3, 8, true});

  // Sell 7 at 10000 -> fills id 1 completely (5) and 2 from id 2 (leaving 8)
  auto trades = book.add_order({10000, 4, 7, false});
  check(stats, trades.size() == 1 && trades[0].trade_qty == 7,
        "Sell matches across FIFO orders at same price level");

  // Canceling already-filled id 1 should return false
  check(stats, !book.cancel_order(1), "Cancel filled order returns false");

  // Canceling partially-filled id 2 should remove its remaining 8 and expose 9900
  check(stats, book.cancel_order(2), "Cancel remaining order id 2 succeeds");
  check(stats, book.best_bid() == 9900,
        "Best bid drops to 9900 after canceling last order at 10000");

  // Double cancel returns false
  check(stats, !book.cancel_order(2), "Double cancel returns false");
}

} // namespace

int main() {
  TestStats stats;

  test_empty_book(stats);
  test_invalid_qty_guard(stats);
  test_resting_levels_and_spread(stats);
  test_maker_price_and_partial_fill(stats);
  test_multi_level_sweep(stats);
  test_fifo_and_cancel(stats);

  std::cout << "\n=== Summary: " << stats.passed << " passed, " << stats.failed
            << " failed ===\n";
  return stats.failed == 0 ? 0 : 1;
}
