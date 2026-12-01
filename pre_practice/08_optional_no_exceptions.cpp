/*
 * ============================================================================
 * [08] std::optional과 예외 없는 에러 처리 — "왜 throw를 안 쓸까?"
 * ============================================================================
 * 실행 방법:
 *   clang++ -std=c++20 -Wall -Wextra -Wpedantic
 * pre_practice/08_optional_no_exceptions.cpp -o build/08 && ./build/08
 *
 * [Low-Latency 핵심 개념: No Exceptions (-fno-exceptions)]
 * 1. try / throw / catch 는 예외가 터지는 순간 스택을 거슬러 올라가며(Stack
 * Unwinding) 메모리를 정리하느라 실행 시간이 수천 나노초 이상 튈 수 있습니다.
 * 2. 그래서 많은 저지연/임베디드 C++ 코드에서는 예외 대신
 *    "값이 있을 수도, 없을 수도 있음"을 표현하는 `std::optional<T>`
 * (<optional>)를 씁니다!
 *
 * 사용법 요약:
 *   - 실패 시: `return std::nullopt;`
 *   - 성공 시: `return value;`
 *   - 받는 쪽: `if (auto res = func(); res.has_value()) { ... *res ... }`
 *              또는 간단히 `if (auto res = func()) { ... *res ... }`
 * ============================================================================
 */

// #include <charconv>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string_view>
// #include <system_error>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: 안전한 정수 나눗셈 safe_divide(a, b)를 구현하세요.
// 조건: b == 0 이면 std::nullopt 리턴, 아니면 a / b 리턴.
// ----------------------------------------------------------------------------
std::optional<int64_t> safe_divide(int64_t a, int64_t b) {
  if (b == 0) return std::nullopt;
  return a / b;
}

// ----------------------------------------------------------------------------
// TODO 2: 양수 가격 문자열 파싱 (깨진 입력 방어하기!)
// 조건:
//   - sv가 비어 있으면 std::nullopt
//   - '0' ~ '9' 이외의 문자가 하나라도 있으면 std::nullopt
//   - 파싱한 값이 0 이하이면 std::nullopt
//   - 정상 양수면 int64_t 값 리턴
// ----------------------------------------------------------------------------
std::optional<int64_t> parse_positive_price(std::string_view sv) {
  if (sv.empty()) return std::nullopt;
  std::int64_t price = 0;
  for (char c : sv) {
    if (c < '0' || c > '9') return std::nullopt;
    price = (price * 10) + (c - '0');
  }

  if (price == 0) return std::nullopt;

  return price;
}

// ----------------------------------------------------------------------------
// TODO 3: 여러 입력(inputs) 중 정상인 가격만 골라서 합계를 구하세요.
// 깨진 데이터("", "-50", "ABC", "0")는 무시하고 정상 가격만 더해야 합니다!
// ----------------------------------------------------------------------------
int64_t sum_valid_prices(const std::vector<std::string_view>& inputs) {
  /*
  int64_t total_price = 0;
  for (const auto& element : inputs) {
    int val = 0;

    const char* first = element.data();
    const char* last = element.data() + element.size();
    auto [ptr, ec] = std::from_chars(first, last, val);

    if (ec == std::errc{} && ptr == last) { total_price += val; }
  }
  return total_price;
  */
  int64_t total_price = 0;
  for (std::string_view element : inputs) {
    // total_price += parse_positive_price(element).value_or(0);
    const auto val = parse_positive_price(element);
    if (val) total_price += *val;
  }
  return total_price;
}

int main() {
  int passed = 0;
  int total = 0;
  auto check = [&](bool ok, const char* name) {
    ++total;
    if (ok) ++passed;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
  };

  auto d1 = safe_divide(20, 4);
  auto d2 = safe_divide(20, 0);
  check(d1.has_value() && *d1 == 5 && !d2.has_value(),
        "TODO 1: 0으로 나누기 안전 방어");

  check(parse_positive_price("10500") == 10500, "TODO 2-1: 정상 가격");
  check(!parse_positive_price("").has_value(), "TODO 2-2: 빈 문자열 방어");
  check(!parse_positive_price("12a4").has_value(),
        "TODO 2-3: 문자 섞인 입력 방어");
  check(!parse_positive_price("0").has_value(), "TODO 2-4: 가격 0 방어");

  std::vector<std::string_view> feed = {"100", "",    "BAD", "250",
                                        "0",   "-10", "50"};
  check(sum_valid_prices(feed) == 400LL,
        "TODO 3: 정상 가격만 합산 (100+250+50=400)");

  std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
  return 0;
}
