/*
 * ============================================================================
 * [03] 값 복사 vs 참조(&, const &) — "복사 비용을 0으로 줄이는 핵심"
 * ============================================================================
 * 실행 방법 (속도 차이를 보려면 -O2 추천!):
 *   clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic pre_practice/03_references_zero_copy.cpp -o build/03 && ./build/03
 *
 * [왜 Low-Latency C++에서 '&'가 생명일까?]
 * 1. `void f(std::vector<int> v)`       -> 함수 부를 때마다 vector 전체를 새 메모리에 복사!
 * 2. `void f(const std::vector<int>& v)`-> 복사 0번! 주소(참조)만 넘겨서 읽기 전용으로 사용.
 * 3. `void f(int& x)`                   -> 복사 0번! 원본 변수를 직접 수정.
 *
 * 아래 main() 끝부분에는 복사 vs 참조 속도 비교 실험도 들어있습니다. 직접 비교해 보세요!
 * ============================================================================
 */

#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: 두 정수의 값을 서로 바꾸는 swap_int 함수를 완성하세요.
// 주의: a와 b 모두 int& (참조)이므로 임시 변수 temp를 써서 바꾸면 원본이 바뀝니다.
// ----------------------------------------------------------------------------
void swap_int(int& a, int& b) {
    int temp;
    temp = a;
    a = b;
    b = temp;
}

// ----------------------------------------------------------------------------
// TODO 2: max_val 과 min_val 을 한 번에 갱신하세요 (참조 출력 파라미터 패턴).
// Low-Latency 코드에서는 새 struct/tuple을 만들기보다 참조(&)로 결과를 채우기도 합니다.
// 조건: new_sample이 max_val보다 크면 max_val 갱신, min_val보다 작으면 min_val 갱신.
// ----------------------------------------------------------------------------
void update_min_max(std::int64_t new_sample, std::int64_t& min_val, std::int64_t& max_val) {
    if (new_sample <= min_val) min_val = new_sample;
    if (new_sample >= max_val) max_val = new_sample;
}

// ----------------------------------------------------------------------------
// TODO 3: const & 로 받은 큰 데이터(data)에서 모든 원소의 합을 구하세요.
// ----------------------------------------------------------------------------
int64_t sum_by_const_ref(const std::vector<int>& data) {
    int64_t sum = 0;
    for (int n : data){
        sum += n;
    }
    return sum;
}

// 비교 실험용: 일부러 값 복사(Pass-by-Value)로 받는 버전
int64_t sum_by_value_copy(std::vector<int> data) {
    int64_t sum = 0;
    for (int x : data) {
        sum += x;
    }
    return sum;
}

int main() {
    int passed = 0;
    int total = 0;
    auto start = std::chrono::steady_clock::now();
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    int x = 10, y = 99;
    swap_int(x, y);
    check(x == 99 && y == 10, "TODO 1: 참조로 두 값 바꾸기");

    int64_t lo = 100, hi = 100;
    update_min_max(85, lo, hi);
    update_min_max(130, lo, hi);
    update_min_max(110, lo, hi);
    check(lo == 85 && hi == 130, "TODO 2: min/max 동시 갱신");

    std::vector<int> small = {1, 2, 3, 4, 5};
    check(sum_by_const_ref(small) == 15LL, "TODO 3: const & 로 합계 구하기");

    // --- 복사 vs const & 속도 차이 직접 눈으로 확인하기 ---
    if (passed == total) {
        std::vector<int> big(100000, 1);
        volatile int64_t sink = 0;

        auto t1 = std::chrono::steady_clock::now();
        for (int i = 0; i < 200; ++i) {
            sink = sum_by_value_copy(big); // 매번 400KB 복사 발생!
        }
        auto t2 = std::chrono::steady_clock::now();
        for (int i = 0; i < 200; ++i) {
            sink = sum_by_const_ref(big);  // 복사 0번!
        }
        auto t3 = std::chrono::steady_clock::now();
        (void)sink;

        auto copy_us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        auto ref_us = std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count();
        std::cout << "\n[벤치마크] 값 복사 200회: " << copy_us << " us vs const & 200회: "
                  << ref_us << " us\n";
    }
    auto end = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end-start).count();
    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    std::cout <<"elasped: " << elapsed << " nanoseconds\n";
    return 0;
}
