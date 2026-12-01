/*
 * ============================================================================
 * [04] struct와 메모리 레이아웃 — 필드 순서만 바꿔도 메모리가 줄어든다고?
 * ============================================================================
 * 실행 방법:
 *   clang++ -std=c++20 -Wall -Wextra -Wpedantic pre_practice/04_struct_and_memory_layout.cpp -o build/04 && ./build/04
 *
 * [Low-Latency 핵심 개념: Alignment & Padding]
 * CPU는 메모리를 읽을 때 1바이트씩 읽지 않고 8바이트 / 64바이트(Cache Line) 단위로 읽습니다.
 * 그래서 컴파일러는 struct 안의 변수들이 자기 크기의 배수 주소에 놓이도록
 * 중간에 빈 공간(Padding)을 몰래 끼워 넣습니다!
 *
 * 예시 (BadLayout):
 *   char a;     // 1B (+ 7B 패딩!)
 *   int64_t b;  // 8B
 *   char c;     // 1B (+ 7B 패딩!)
 *   -> 실제 데이터는 10B인데 sizeof(BadLayout) == 24바이트!
 *
 * 예시 (GoodLayout - 큰 타입부터 작은 타입 순서로 배치):
 *   int64_t b;  // 8B
 *   char a;     // 1B
 *   char c;     // 1B (+ 6B 패딩)
 *   -> sizeof(GoodLayout) == 16바이트! (33% 절약 -> 캐시 라인에 더 많이 들어감)
 * ============================================================================
 */

#include <cstdint>
#include <iostream>

struct BadTick {
    bool is_buy;       // 1B
    int64_t price;     // 8B
    char exchange;     // 1B
    int32_t qty;       // 4B
    uint8_t flags;     // 1B
};

// ----------------------------------------------------------------------------
// TODO 1: BadTick과 똑같은 5개 필드를 가지되,
// 필드 순서만 재배치해서 sizeof(CompactTick) <= 16 바이트가 되게 만드세요!
// ----------------------------------------------------------------------------
struct CompactTick {
    // 여기에 5개 필드를 순서만 바꿔서 선언하세요 (기본 상태는 빈 struct라 1B이므로 아래 TODO2도 맞춰야 함)
    int64_t price;
    int32_t qty;
    uint8_t flags;
    bool is_buy;
    char exchange;
};
static_assert(sizeof(CompactTick) == 16);

// ----------------------------------------------------------------------------
// TODO 2: CompactTick을 받아 거래 금액(price * qty)을 int64_t로 리턴하세요.
// ----------------------------------------------------------------------------
int64_t tick_notional(const CompactTick& tick) {
    return tick.price * tick.qty;
}

// ----------------------------------------------------------------------------
// TODO 3: Cache Line(64바이트) 하나에 CompactTick이 최대 몇 개 들어가는지 계산하세요.
// ----------------------------------------------------------------------------
constexpr std::size_t kCacheLine = 64;
std::size_t ticks_per_cache_line() {
    return  kCacheLine / sizeof(CompactTick);
}

int main() {
    int passed = 0;
    int total = 0;
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    std::cout << "[참고] sizeof(BadTick)     = " << sizeof(BadTick) << " bytes\n";
    std::cout << "[참고] sizeof(CompactTick) = " << sizeof(CompactTick) << " bytes\n\n";

    check(sizeof(CompactTick) <= 16, "TODO 1: CompactTick 크기를 16바이트 이하로 줄이기");

    CompactTick t{};
    t.is_buy = true;
    t.price = 15000;
    t.exchange = 'N';
    t.qty = 200;
    t.flags = 1;
    check(tick_notional(t) == 3000000LL, "TODO 2: CompactTick 거래 금액 계산");

    check(ticks_per_cache_line() == (64 / sizeof(CompactTick)) && ticks_per_cache_line() >= 4,
          "TODO 3: 64B 캐시 라인당 들어가는 Tick 개수");

    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    return 0;
}
