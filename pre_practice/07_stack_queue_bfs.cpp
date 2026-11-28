/*
 * ============================================================================
 * [07] std::stack, std::queue & 2D Grid BFS
 * ============================================================================
 * 컴파일 & 실행:
 *   clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined 07_stack_queue_bfs.cpp -o 07_out && ./07_out
 *
 * [Java / Python과 가장 다른 함정]
 * - C++에서 st.pop()과 q.pop()은 값을 리턴하지 않습니다 (void)!
 *   반드시 아래 2줄로 꺼내야 합니다:
 *     auto x = st.top();  st.pop();   // stack은 top()
 *     auto y = q.front(); q.pop();    // queue는 front()
 * - 비어있는 상태에서 top()/front()/pop()을 호출하면 즉시 크래시(UB)입니다.
 * ============================================================================
 */

#include <iostream>
#include <queue>
#include <stack>
#include <string>
#include <utility>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: 괄호 유효성 검사 (Valid Parentheses)
// '(', ')', '{', '}', '[', ']' 로 이루어진 문자열이 올바르게 닫혔는지 판별하세요.
// 예시: "({[]})" -> true, "([)]" -> false, "(((" -> false
// ----------------------------------------------------------------------------
bool is_valid_brackets(const std::string& s) {
    // 여기에 작성 (std::stack<char> 사용)
    (void)s;
    return false;
}

// ----------------------------------------------------------------------------
// TODO 2: 2D 미로 최단 거리 (BFS)
// grid[r][c] == 0 은 이동 가능, 1 은 벽입니다.
// (0, 0)에서 (R-1, C-1)까지 상하좌우로 이동하는 최단 이동 횟수를 리턴하세요.
// 도달 불가능하면 -1 리턴. (시작점 (0, 0)의 거리는 0)
// 힌트:
//   - std::vector<std::vector<int>> dist(R, std::vector<int>(C, -1));
//   - std::queue<std::pair<int, int>> q;
//   - const int dr[4] = {-1, 1, 0, 0};
//   - const int dc[4] = {0, 0, -1, 1};
// ----------------------------------------------------------------------------
int shortest_path(const std::vector<std::vector<int>>& grid) {
    // 여기에 작성
    (void)grid;
    return -1;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::cout << std::boolalpha;
    std::cout << "({[]}): " << is_valid_brackets("({[]})") << '\n'; // 기대: true
    std::cout << "([)]  : " << is_valid_brackets("([)]") << '\n';   // 기대: false

    std::vector<std::vector<int>> maze = {
        {0, 0, 1, 0},
        {1, 0, 1, 0},
        {0, 0, 0, 0},
        {0, 1, 1, 0}
    };
    // 기대 출력: 6
    std::cout << "shortest path: " << shortest_path(maze) << '\n';

    return 0;
}
