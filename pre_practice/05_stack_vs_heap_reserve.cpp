/*
 * ============================================================================
 * [05] Stack vs Heap, std::array vs std::vector::reserve()
 * ============================================================================
 * 실행 방법:
 *   clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic pre_practice/05_stack_vs_heap_reserve.cpp -o build/05 && ./build/05
 *
 * [Low-Latency 절대 규칙: "Hot Path에서 힙 할당(malloc/new) 금지"]
 * 1. Stack 할당 (`int a[4]`, `std::array<int, 4>`):
 *    포인터 하나만 내리면 끝이라 사실상 0 나노초! 크기가 고정일 때 최고입니다.
 *
 * 2. Heap 할당 (`std::vector::push_back` 시 공간이 부족할 때):
 *    OS/메모리 할당자에게 새 땅을 빌리고 -> 기존 데이터를 전부 복사하고 -> 옛 땅을 반납합니다.
 *    엄청 느리고 실행 시간도 들쭉날쭉해집니다(Latency Spike)!
 *
 * 3. 해결책: 크기를 미리 알면 `v.reserve(N)` 으로 시작할 때 한 번만 확보!
 * ============================================================================
 */

#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: std::array<int64_t, 5> (스택 고정 배열, 힙 할당 0번)의
// 모든 원소 합계를 리턴하세요. (std::vector와 똑같이 range-for 사용 가능!)
// ----------------------------------------------------------------------------
std::int64_t sum_fixed_window(const std::array<std::int64_t, 5>& window) {
    std::int64_t sum = 0;
    for (std::int64_t n : window) {
        sum += n;
    }
    return sum;
}

// ----------------------------------------------------------------------------
// TODO 2: 0부터 n-1까지 숫자를 vector에 담아 리턴하되,
// 재할당(reallocation)이 단 한 번도 일어나지 않도록 v.reserve(n)을 사용하세요.
// ----------------------------------------------------------------------------
std::vector<int> build_without_realloc(std::size_t n) {
    std::vector<int> v;
    v.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        v.push_back(static_cast<int>i);
    }
    return v;
}

// ----------------------------------------------------------------------------
// TODO 3: vector에 원소를 push_back할 때 capacity(실제 확보된 용량)가
// 몇 번이나 늘어나는지(재할당 횟수) 직접 세어보세요!
// ----------------------------------------------------------------------------
int count_reallocations(std::size_t n, bool use_reserve) {
    std::vector<int> v;
    if (use_reserve) {
        v.reserve(n);
    }
    int realloc_count = 0;
    // TODO: 0부터 n-1까지 push_back 하면서 capacity가 바뀔 때마다 realloc_count 증가
    for (std::size_t i = 0; i < n; ++i) {
        if (v.size() == v.capacity()) {
            ++realloc_count;
        }
        v.push_back(static_cast<int>i);
    }
    return realloc_count;
}

int main() {
    int passed = 0;
    int total = 0;
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    std::array<int64_t, 5> win = {100, 102, 101, 105, 102};
    check(sum_fixed_window(win) == 510LL, "TODO 1: 스택 고정 배열 std::array 합계");

    auto v = build_without_realloc(1000);
    check(v.size() == 1000 && v.capacity() == 1000 && v[999] == 999,
          "TODO 2: reserve(1000)로 딱 맞게 생성");

    int without_res = count_reallocations(10000, false);
    int with_res = count_reallocations(10000, true);
    std::cout << "[참고] 10,000개 push_back 시 재할당 횟수 -> reserve 없음: "
              << without_res << "회 vs reserve 있음: " << with_res << "회\n";
    check(without_res > 5 && with_res == 0,
          "TODO 3: reserve 미사용(여러 번 재할당) vs 사용(루프 중 재할당 0회) 확인");

    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    return 0;
}
