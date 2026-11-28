/*
 * ============================================================================
 * [05] std::unordered_map, std::unordered_set & std::map
 * ============================================================================
 * 컴파일 & 실행:
 *   clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined 05_hash_map_and_set.cpp -o 05_out && ./05_out
 *
 * [Python dict/set -> C++ Map/Set 핵심]
 * 1. std::unordered_map<K, V>: 해시 테이블, 평균 O(1). (Python dict)
 * 2. std::map<K, V>:           Red-Black Tree, 항상 키 기준 정렬 유지, O(log N).
 *                              (오더북에서 가격대별 호가 정렬할 때 핵심!)
 * 3. 존재 여부 확인:
 *      if (mp.contains(key)) { ... }   // C++20부터 가능!
 *    주의! mp[key]로 읽기만 해도 key가 없으면 기본값(0)이 자동 삽입됩니다.
 * 4. 순회 (Structured Binding):
 *      for (const auto& [k, v] : mp) { ... }
 * ============================================================================
 */

#include <iostream>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: 문자열 벡터에서 각 단어의 등장 횟수를 세어 unordered_map으로 리턴하세요.
// 힌트: freq[word]++; (없는 키는 자동으로 0 생성 후 +1 됨)
// ----------------------------------------------------------------------------
std::unordered_map<std::string, int> count_words(const std::vector<std::string>& words) {
    // 여기에 작성
    (void)words;
    return {};
}

// ----------------------------------------------------------------------------
// TODO 2: 유명한 코테 문제 Two Sum (O(N))
// nums에서 합이 target이 되는 서로 다른 두 인덱스 {i, j}를 찾아 리턴하세요.
// 없으면 {-1, -1} 리턴.
// 힌트: unordered_map<int, int> seen; (값 -> 인덱스 저장)
// ----------------------------------------------------------------------------
std::pair<int, int> two_sum(const std::vector<int>& nums, int target) {
    // 여기에 작성
    (void)nums;
    (void)target;
    return {-1, -1};
}

// ----------------------------------------------------------------------------
// TODO 3: std::map을 이용해 (가격, 수량) 목록을 가격별로 합산하고
// 가격이 낮은 순서대로 출력하세요.
// 예시 입력: {{102, 5}, {100, 10}, {102, 3}, {101, 7}}
// 기대 출력:
//   100 -> 10
//   101 -> 7
//   102 -> 8
// ----------------------------------------------------------------------------
void print_sorted_price_levels(const std::vector<std::pair<int, int>>& orders) {
    // 여기에 작성
    (void)orders;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    // TODO 1 테스트
    auto freq = count_words({"AAPL", "NVDA", "AAPL", "TSLA", "AAPL", "NVDA"});
    std::cout << "AAPL count: " << freq["AAPL"] << '\n'; // 기대: 3
    std::cout << "NVDA count: " << freq["NVDA"] << '\n'; // 기대: 2

    // TODO 2 테스트 (기대: 0, 1 또는 1, 0 -> 2 + 7 = 9)
    auto [i, j] = two_sum({2, 7, 11, 15}, 9);
    std::cout << "two_sum indices: " << i << ", " << j << '\n';

    // TODO 3 테스트
    std::cout << "price levels:\n";
    print_sorted_price_levels({{102, 5}, {100, 10}, {102, 3}, {101, 7}});

    return 0;
}
