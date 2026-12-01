/*
 * ============================================================================
 * [06] CPU 캐시 지역성(Cache Locality) & O(1) Swap-and-Pop 트릭
 * ============================================================================
 * 실행 방법 (속도 비교를 보려면 -O2 필수!):
 *   clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic pre_practice/06_contiguous_vs_linked.cpp -o build/06 && ./build/06
 *
 * [Low-Latency 핵심 개념: 왜 std::vector가 std::list보다 수십 배 빠를까?]
 * 1. std::vector: 원소들이 메모리에 나란히 붙어 있음(Contiguous).
 *    CPU가 한 칸을 읽을 때 옆에 있는 64바이트(Cache Line)를 미리 싹 긁어와(Prefetch)
 *    다음 원소를 읽을 때 RAM까지 안 가고 CPU 캐시에서 바로 꺼냅니다!
 *
 * 2. std::list (연결 리스트): 원소들이 힙 메모리 여기저기에 흩어져 있어
 *    매번 포인터를 따라 RAM을 뒤져야 합니다(Cache Miss 폭발!).
 *
 * 3. Swap-and-Pop 트릭:
 *    vector 중간 원소를 erase()로 지우면 뒤 원소를 다 한 칸씩 당겨야 해서 느립니다(O(N)).
 *    만약 "순서가 상관없다면", 지울 자리에 맨 뒤 원소(back)를 덮어쓰고 pop_back()하면 O(1)입니다!
 * ============================================================================
 */

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <list>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: std::vector<int> 의 모든 원소 합계를 리턴하세요.
// ----------------------------------------------------------------------------
std::int64_t sum_vector(const std::vector<int>& v) {
    std::int64_t sum = 0;
    for (int n : v) {
        sum += n;
    }

    return sum;
}

// ----------------------------------------------------------------------------
// TODO 2: std::list<int> 의 모든 원소 합계를 리턴하세요.
// (문법은 vector와 똑같이 range-for 를 쓰면 됩니다!)
// ----------------------------------------------------------------------------
std::int64_t sum_list(const std::list<int>& lst) {
    std::int64_t sum = 0;
    for (int n : lst) {
        sum += n;
    }

    return sum;
}

// ----------------------------------------------------------------------------
// TODO 3: O(1) Swap-and-Pop 삭제 구현하기
// v[idx] 를 삭제하되, 뒤 원소를 앞으로 다 당기지 말고:
//   1) idx >= v.size() 이면 아무것도 하지 않고 return
//   2) v[idx] 에 v.back() 값을 덮어쓴 뒤
//   3) v.pop_back() 호출
// 예시: {10, 20, 30, 40} 에서 idx=1(20) 삭제 -> {10, 40, 30}
// ----------------------------------------------------------------------------
void swap_and_pop(std::vector<int>& v, std::size_t idx) {
    if (idx >= v.size()) return;

    if (idx < v.size()-1) v[idx] = v.back();
    
    v.pop_back();
}

int main() {
    int passed = 0;
    int total = 0;
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    std::vector<int> vec_small = {1, 2, 3, 4, 5};
    std::list<int> list_small = {1, 2, 3, 4, 5};

    check(sum_vector(vec_small) == 15LL, "TODO 1: vector 합계");
    check(sum_list(list_small) == 15LL, "TODO 2: list 합계");

    std::vector<int> items = {10, 20, 30, 40};
    swap_and_pop(items, 1);
    check(items.size() == 3 && items[0] == 10 && items[1] == 40 && items[2] == 30,
          "TODO 3-1: Swap-and-Pop으로 O(1) 중간 삭제");
    swap_and_pop(items, 99); // 범위 밖 인덱스 방어
    check(items.size() == 3, "TODO 3-2: 잘못된 인덱스 방어");

    // --- Cache Locality 벤치마크 (100만 개 순회 비교) ---
    if (passed == total) {
        constexpr int N = 1000000;
        std::vector<int> big_vec(N, 1);
        std::list<int> big_list(N, 1);
        volatile int64_t sink = 0;

        auto t1 = std::chrono::steady_clock::now();
        sink = sum_vector(big_vec);
        auto t2 = std::chrono::steady_clock::now();
        sink = sum_list(big_list);
        auto t3 = std::chrono::steady_clock::now();
        (void)sink;

        auto vec_us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        auto list_us = std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count();
        std::cout << "\n[벤치마크] 100만 개 합산 -> vector: " << vec_us
                  << " us vs list: " << list_us << " us\n";
    }

    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    return 0;
}
