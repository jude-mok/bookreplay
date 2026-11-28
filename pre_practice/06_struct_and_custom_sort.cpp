/*
 * ============================================================================
 * [06] struct, std::sort, Lambda Comparator & Binary Search
 * ============================================================================
 * 컴파일 & 실행:
 *   clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined 06_struct_and_custom_sort.cpp -o 06_out && ./06_out
 *
 * [코테 필수 정렬 & 이분탐색 문법]
 * 1. 기본 정렬:    std::sort(v.begin(), v.end());
 * 2. 내림차순:     std::sort(v.begin(), v.end(), std::greater<int>());
 * 3. 커스텀 정렬 (Lambda):
 *      std::sort(v.begin(), v.end(), [](const Order& a, const Order& b) {
 *          if (a.price != b.price) return a.price > b.price; // 가격 내림차순
 *          return a.id < b.id;                               // ID 오름차순
 *      });
 *    주의! Comparator에서 <= 나 >= 를 쓰면 런타임 크래시(UB)가 날 수 있습니다.
 *    반드시 엄격한 비교(< 또는 >)만 사용하세요.
 * 4. 이분탐색:     std::lower_bound(v.begin(), v.end(), target)
 *                  -> 정렬된 벡터에서 target 이상인 첫 원소의 iterator 리턴 (O(log N))
 * ============================================================================
 */

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

struct Order {
    uint64_t id;
    int64_t price;
    uint32_t qty;
};

// ----------------------------------------------------------------------------
// TODO 1: 매수(Bid) 호가 우선순위대로 orders를 제자리 정렬하세요.
// 정렬 기준:
//   1순위: price 내림차순 (비싼 가격이 먼저)
//   2순위: price가 같으면 id 오름차순 (먼저 들어온 주문이 먼저 - Price-Time Priority!)
// ----------------------------------------------------------------------------
void sort_bids(std::vector<Order>& orders) {
    // 여기에 작성
    (void)orders;
}

// ----------------------------------------------------------------------------
// TODO 2: 오름차순 정렬된 nums에서 [low, high] 구간 안에 있는 원소 개수를
// O(log N)으로 구하세요.
// 힌트: std::lower_bound(..., low) 와 std::upper_bound(..., high)의 거리(it2 - it1)
// ----------------------------------------------------------------------------
int count_in_range(const std::vector<int>& sorted_nums, int low, int high) {
    // 여기에 작성
    (void)sorted_nums;
    (void)low;
    (void)high;
    return 0;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    // TODO 1 테스트
    // 기대 순서: (id=2, p=105), (id=4, p=105), (id=1, p=100), (id=3, p=100)
    std::vector<Order> bids = {
        {3, 100, 10},
        {2, 105, 5},
        {1, 100, 20},
        {4, 105, 8}
    };
    sort_bids(bids);
    std::cout << "sorted bids:\n";
    for (const auto& o : bids) {
        std::cout << "  id=" << o.id << " price=" << o.price << " qty=" << o.qty << '\n';
    }

    // TODO 2 테스트 (기대 출력: 4 -> 20, 30, 30, 40)
    std::vector<int> nums = {10, 20, 30, 30, 40, 50, 60};
    std::cout << "count in [20, 40]: " << count_in_range(nums, 20, 40) << '\n';

    return 0;
}
