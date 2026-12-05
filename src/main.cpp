#include "../include/PrototypeEngine.hpp"

#include <iostream>
#include <vector>

namespace {

void print_top_of_book(OrderBookV1& book) {
  std::cout << "Best Bid: ";
  if (auto b = book.best_bid()) {
    std::cout << *b;
  } else {
    std::cout << "NONE";
  }
  std::cout << " | Best Ask: ";
  if (auto a = book.best_ask()) {
    std::cout << *a;
  } else {
    std::cout << "NONE";
  }
  std::cout << '\n';
}

} // namespace

int main() {
  OrderBookV1 book;

  const std::vector<bookreplay::PersonalOrder> sample_orders = {
      {10000, 1, 10, true},
      {10100, 2, 15, false},
      {10100, 3, 5, true},
      {9950, 4, 20, true},
  };

  for (const auto& order : sample_orders) {
    auto trades = book.add_order(order);
    std::cout << "Order #" << order.order_id << " ("
              << (order.is_buy ? "BUY " : "SELL ") << order.qty << " @ "
              << order.price << ") -> trades: " << trades.size() << '\n';
    for (const auto& t : trades) {
      std::cout << "  FILL " << t.trade_qty << " @ " << t.trade_price << '\n';
    }
    print_top_of_book(book);
  }

  std::cout << "\nCancel order #4: "
            << (book.cancel_order(4) ? "OK" : "NOT FOUND") << '\n';
  print_top_of_book(book);

  return 0;
}
