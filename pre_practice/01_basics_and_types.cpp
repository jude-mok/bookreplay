/*
 * ============================================================================
 * [01] 고정 크기 정수, 메모리 크기(sizeof), 그리고 왜 double 대신 정수를 쓸까?
 * ============================================================================
 * 실행 방법 (레포 루트에서):
 *   clang++ -std=c++20 -Wall -Wextra -Wpedantic pre_practice/01_basics_and_types.cpp -o build/01 && ./build/01
 *
 * [Low-Latency C++ 첫걸음]
 * 1. 메모리 크기 의식하기:
 *    Python/JS는 숫자 하나가 수십 바이트 객체지만, C++은 정확히 몇 바이트 쓰는지
 *    개발자가 직접 고릅니다. (int32_t = 4바이트, int64_t = 8바이트, char = 1바이트)
 *    데이터가 작을수록 CPU 캐시에 더 많이 들어가서 프로그램이 빨라집니다!
 *
 * 2. 오버플로우 조심:
 *    int32_t는 최대 약 21억까지만 들어갑니다. 금액/나노초 타임스탬프/누적합은
 *    반드시 `int64_t` (또는 양수 전용 `uint64_t`)를 씁니다.
 *
 * 3. 왜 금융/저지연에서 double을 피할까?
 *    double은 2진수 근사값이라 `0.1 + 0.2 == 0.3` 이 false입니다.
 *    가격이나 시간은 정수(센트, 틱, 나노초)로 다루면 오차가 0이고 연산도 더 단순합니다.
 * ============================================================================
 */

#include <cmath>
#include <cstdint>
#include <iostream>

// ----------------------------------------------------------------------------
// TODO 1: 가격(price) * 수량(qty) 총 금액을 int64_t로 계산하세요.
// 주의: 그냥 `price * qty`를 하면 int32_t끼리 곱해져 오버플로우가 납니다!
// ----------------------------------------------------------------------------
int64_t calc_notional(int32_t price, int32_t qty) {
    return static_cast<int64_t>(price) * qty;
}

// ----------------------------------------------------------------------------
// TODO 2: 달러(double) 금액을 센트(int64_t) 단위 정수로 변환하세요.
// 예시: 19.99 -> 1999, 10.5 -> 1050
// ----------------------------------------------------------------------------
int64_t dollars_to_cents(double dollars) {
    return std::llround(dollars * 100.0);
}

// ----------------------------------------------------------------------------
// TODO 3: 초(seconds)를 나노초(nanoseconds, 1초 = 1,000,000,000 ns)로 바꾸세요.
// Low-Latency에서는 밀리초(ms)보다 마이크로초(us), 나노초(ns) 단위를 주로 씁니다!
// ----------------------------------------------------------------------------
int64_t seconds_to_ns(int32_t seconds) {
    int64_t ns = static_cast<int64_t>(seconds) * 1000000000;
    return ns;
}

// ----------------------------------------------------------------------------
// TODO 4: 총합(total_sum)과 개수(count)로 실수 평균값을 구하세요.
// 조건: count <= 0 이면 0.0을 리턴하세요.
// ----------------------------------------------------------------------------
double calc_average(int64_t total_sum, int64_t count) {
    if(count <= 0){
        return 0.0;
    }
    return static_cast<double>(total_sum)/count;
}

int main() {
    int passed = 0;
    int total = 0;
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    std::cout << "[참고] sizeof(int32_t)=" << sizeof(int32_t)
              << "B, sizeof(int64_t)=" << sizeof(int64_t) << "B\n";
    std::cout << std::boolalpha
              << "[참고] 0.1 + 0.2 == 0.3 ? -> " << (0.1 + 0.2 == 0.3) << "\n\n";

    check(calc_notional(100, 50) == 5000LL, "TODO 1-1: 기본 곱셈");
    check(calc_notional(100000, 30000) == 3000000000LL, "TODO 1-2: 32비트 오버플로우 방지");

    check(dollars_to_cents(12.34) == 1234LL, "TODO 2-1: 12.34 -> 1234 센트");
    check(dollars_to_cents(19.99) == 1999LL, "TODO 2-2: 19.99 부동소수점 오차 방어");

    check(seconds_to_ns(3) == 3000000000LL, "TODO 3: 3초 -> 30억 나노초");

    check(std::abs(calc_average(105, 2) - 52.5) < 1e-9, "TODO 4-1: 소수점 포함 평균");
    check(std::abs(calc_average(100, 0) - 0.0) < 1e-9, "TODO 4-2: 0으로 나누기 방어");

    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    return 0;
}
