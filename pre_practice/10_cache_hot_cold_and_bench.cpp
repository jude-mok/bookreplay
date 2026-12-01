/*
 * ============================================================================
 * [10] 실전 마무리: Hot/Cold 데이터 분리 + Branchless 기초 + 벤치마크
 * ============================================================================
 * 실행 방법 (반드시 -O2 켜고 속도 차이를 보세요!):
 *   clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic
 * pre_practice/10_cache_hot_cold_and_bench.cpp -o build/10 && ./build/10
 *
 * [Low-Latency 핵심 개념 2가지]
 * 1. Hot / Cold 데이터 분리:
 *    계산할 때마다 매번 쓰는 필드(Hot: price, qty)와 거의 안 쓰는 필드(Cold:
 * 128바이트 메모)를 한 struct에 묶어두면, CPU 캐시에 쓸모없는 128바이트 메모가
 * 딸려와 캐시가 낭비됩니다! 자주 계산하는 Hot 데이터만 따로 모아 작은 배열로
 * 만들면 속도가 크게 빨라집니다.
 *
 * 2. Branchless (분기 없는 코드):
 *    CPU는 `if` 분기를 미리 예측(Branch Prediction)해서 실행하는데,
 *    랜덤한 데이터로 예측이 자꾸 틀리면 파이프라인이 깨져 수십 사이클을 손해
 * 봅니다. 간단한 `if`는 산술 연산으로 바꿀 수 있습니다! 예: is_sell이 true(1)면
 * +fee, false(0)면 +0
 *          -> `static_cast<int64_t>(is_sell) * fee`
 * ============================================================================
 */

#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

struct HeavyQuote {
  int64_t price;
  int32_t qty;
  char broker_note[128]; // 계산엔 안 쓰이는 무거운 Cold 데이터!
};

struct HotQuote {
  int64_t price;
  int32_t qty;
};

// ----------------------------------------------------------------------------
// TODO 1: HeavyQuote 배열에서 모든 (price * qty)의 총합을 구하세요.
// ----------------------------------------------------------------------------
int64_t sum_heavy_notionals(const std::vector<HeavyQuote>& quotes) {
  std::int64_t total_notional = 0;
  for (const auto& quote : quotes) {
    std::int64_t current_notional = quote.price * quote.qty;
    total_notional += current_notional;
  }
  return total_notional;
}

// ----------------------------------------------------------------------------
// TODO 2: HotQuote 배열에서 모든 (price * qty)의 총합을 구하세요.
// ----------------------------------------------------------------------------
int64_t sum_hot_notionals(const std::vector<HotQuote>& quotes) {
  std::int64_t total_notional = 0;
  for (const auto& quote : quotes) {
    std::int64_t current_notional = quote.price * quote.qty;
    total_notional += current_notional;
  }
  return total_notional;
}

// ----------------------------------------------------------------------------
// TODO 3: if 문 없이(Branchless) 매도 수수료를 계산하세요!
// 조건:
//   - is_sell == true  이면 fee 리턴
//   - is_sell == false 이면 0 리턴
//   - 단, 삼항연산자(?:)나 if 문을 쓰지 말고 bool->정수 변환으로 계산해 보세요!
// ----------------------------------------------------------------------------
int64_t calc_sell_fee_branchless(bool is_sell, int64_t fee) {
  return static_cast<int64_t>((is_sell)*fee);
}

int main() {
  int passed = 0;
  int total = 0;
  auto check = [&](bool ok, const char* name) {
    ++total;
    if (ok) ++passed;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
  };

  std::cout << "[참고] sizeof(HeavyQuote) = " << sizeof(HeavyQuote)
            << "B vs sizeof(HotQuote) = " << sizeof(HotQuote) << "B\n\n";

  std::vector<HeavyQuote> hq_sample = {{100, 2, "A"}, {200, 3, "B"}};
  std::vector<HotQuote> hot_sample = {{100, 2}, {200, 3}};

  check(sum_heavy_notionals(hq_sample) == 800LL, "TODO 1: HeavyQuote 합산");
  check(sum_hot_notionals(hot_sample) == 800LL, "TODO 2: HotQuote 합산");
  check(calc_sell_fee_branchless(true, 15) == 15LL &&
            calc_sell_fee_branchless(false, 15) == 0LL,
        "TODO 3: Branchless 수수료 계산");

  // --- Hot vs Cold 캐시 효율 벤치마크 (100만 건) ---
  if (passed == total) {
    constexpr std::size_t N = 1000000;
    std::vector<HeavyQuote> heavy(N, HeavyQuote{100, 5, "note"});
    std::vector<HotQuote> hot(N, HotQuote{100, 5});
    volatile int64_t sink = 0;

    auto t1 = std::chrono::steady_clock::now();
    sink = sum_heavy_notionals(heavy);
    auto t2 = std::chrono::steady_clock::now();
    sink = sum_hot_notionals(hot);
    auto t3 = std::chrono::steady_clock::now();
    (void)sink;

    auto heavy_us =
        std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
    auto hot_us =
        std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count();
    std::cout << "\n[벤치마크] 100만 건 합산 -> HeavyQuote: " << heavy_us
              << " us vs HotQuote: " << hot_us << " us\n";
  }

  std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
  return 0;
}
