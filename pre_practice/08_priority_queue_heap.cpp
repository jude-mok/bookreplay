/*
 * ============================================================================
 * [08] std::priority_queue (Max Heap, Min Heap & Custom Heap)
 * ============================================================================
 * 컴파일 & 실행:
 *   clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined 08_priority_queue_heap.cpp -o 08_out && ./08_out
 *
 * [Python heapq와 정반대! 꼭 외워야 할 문법]
 * 1. 기본은 Max Heap (가장 큰 값이 top):
 *      std::priority_queue<int> max_pq;
 * 2. Min Heap (가장 작은 값이 top):
 *      std::priority_queue<int, std::vector<int>, std::greater<int>> min_pq;
 * 3. Struct용 Custom Comparator:
 *      struct Compare {
 *          bool operator()(const Task& a, const Task& b) const {
 *              // 주의! priority_queue는 "true를 리턴하면 a가 b보다 아래(우선순위 낮음)"
 *              // 즉, std::sort와 부등호 방향이 반대입니다!
 *              return a.priority > b.priority; // priority 숫자가 작을수록 top에 옴
 *          }
 *      };
 *      std::priority_queue<Task, std::vector<Task>, Compare> pq;
 * ============================================================================
 */

#include <functional>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: nums에서 가장 큰 K개의 숫자를 오름차순으로 리턴하세요.
// 조건: 전체 정렬 O(N log N) 대신, 크기 K짜리 Min Heap을 써서 O(N log K)로 풀기!
// 힌트: min_pq.push(x); if (min_pq.size() > k) min_pq.pop();
// ----------------------------------------------------------------------------
std::vector<int> top_k_largest(const std::vector<int>& nums, size_t k) {
    // 여기에 작성
    (void)nums;
    (void)k;
    return {};
}

// ----------------------------------------------------------------------------
// TODO 2: Custom Priority Queue
// priority 숫자가 작을수록 먼저 처리되고, 같으면 id가 작은 작업이 먼저 처리되도록
// Compare struct를 완성해서 작업 이름을 순서대로 리턴하세요.
// ----------------------------------------------------------------------------
struct Task {
    int id;
    int priority;
    std::string name;
};

struct TaskCompare {
    bool operator()(const Task& a, const Task& b) const {
        // 여기에 작성 (priority 오름차순, 같으면 id 오름차순이 top에 오도록)
        (void)a;
        (void)b;
        return false;
    }
};

std::vector<std::string> run_tasks(const std::vector<Task>& tasks) {
    // 여기에 작성
    (void)tasks;
    return {};
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    // TODO 1 테스트 (기대 출력: 50 70 90)
    auto top3 = top_k_largest({10, 90, 30, 70, 20, 50, 40}, 3);
    std::cout << "top 3: ";
    for (int x : top3) {
        std::cout << x << ' ';
    }
    std::cout << '\n';

    // TODO 2 테스트 (기대 출력: alert match log backup)
    std::vector<Task> tasks = {
        {2, 2, "log"},
        {3, 1, "match"},
        {1, 1, "alert"},
        {4, 3, "backup"}
    };
    auto order = run_tasks(tasks);
    std::cout << "task order: ";
    for (const auto& name : order) {
        std::cout << name << ' ';
    }
    std::cout << '\n';

    return 0;
}
