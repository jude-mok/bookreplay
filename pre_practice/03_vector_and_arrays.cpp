/*
 * ============================================================================
 * [03] std::vector (1D & 2D) and Range-for
 * ============================================================================
 * 컴파일 & 실행:
 *   clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined 03_vector_and_arrays.cpp -o 03_out && ./03_out
 *
 * [Python list / Java ArrayList -> C++ std::vector 대응표]
 * - 생성:       std::vector<int> v;              (빈 벡터)
 *               std::vector<int> v(n, 0);        (크기 n, 0으로 초기화)
 * - 2D 배열:    std::vector<std::vector<int>> grid(R, std::vector<int>(C, 0));
 * - 추가/삭제:  v.push_back(x); / v.pop_back();
 * - 크기/확인:  v.size(), v.empty(), v.front(), v.back()
 * - 순회:       for (int x : v) { ... }          (읽기)
 *               for (int& x : v) { x *= 2; }     (원본 수정!)
 * - 성능 팁:    크기를 대충 알면 v.reserve(n)로 재할당 방지
 * ============================================================================
 */

#include <iostream>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: 전체 평균(double) 이상인 원소들만 골라 새 vector로 리턴하세요.
// 주의: nums가 비어있으면 빈 vector를 리턴할 것!
// ----------------------------------------------------------------------------
std::vector<int> filter_above_avg(const std::vector<int>& nums) {
    // 여기에 작성
    (void)nums;
    return {};
}

// ----------------------------------------------------------------------------
// TODO 2: 원본 vector의 모든 원소를 2배로 수정하세요. (Range-for + & 사용)
// ----------------------------------------------------------------------------
void double_all(std::vector<int>& nums) {
    // 여기에 작성
    (void)nums;
}

// ----------------------------------------------------------------------------
// TODO 3: 2D grid(R x C)에서 각 행(row)의 합을 담은 vector<int>를 리턴하세요.
// 예시: {{1, 2, 3}, {4, 5, 6}} -> {6, 15}
// ----------------------------------------------------------------------------
std::vector<int> row_sums(const std::vector<std::vector<int>>& grid) {
    // 여기에 작성
    (void)grid;
    return {};
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::vector<int> data = {10, 20, 30, 40, 50};

    // TODO 1 테스트 (기대 출력: 30 40 50)
    std::vector<int> filtered = filter_above_avg(data);
    std::cout << "above avg: ";
    for (int x : filtered) {
        std::cout << x << ' ';
    }
    std::cout << '\n';

    // TODO 2 테스트 (기대 출력: 20 40 60 80 100)
    double_all(data);
    std::cout << "doubled: ";
    for (int x : data) {
        std::cout << x << ' ';
    }
    std::cout << '\n';

    // TODO 3 테스트 (기대 출력: 6 15)
    std::vector<std::vector<int>> grid = {
        {1, 2, 3},
        {4, 5, 6}
    };
    std::vector<int> sums = row_sums(grid);
    std::cout << "row sums: ";
    for (int s : sums) {
        std::cout << s << ' ';
    }
    std::cout << '\n';

    return 0;
}
