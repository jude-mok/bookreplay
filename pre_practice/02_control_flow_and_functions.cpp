/*
 * ============================================================================
 * [02] Control Flow, Functions & Reference (&, const &)
 * ============================================================================
 * 컴파일 & 실행:
 *   clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined 02_control_flow_and_functions.cpp -o 02_out && ./02_out
 *
 * [Java / Python 개발자가 C++에서 처음 헷갈리는 포인트]
 * 1. Pass by Value가 기본: 함수에 변수를 넘기면 기본적으로 "복사본"이 전달됩니다.
 *    함수 안에서 값을 바꿔도 원본은 안 바뀝니다.
 * 2. Pass by Reference (&): 원본을 직접 수정하고 싶으면 매개변수에 &를 붙입니다.
 *      void add_ten(int& x) { x += 10; }
 * 3. const Reference (const T&): 복사 비용은 없애고 싶지만 원본 수정은 막고 싶을 때
 *    (예: 큰 문자열, 벡터를 읽기 전용으로 넘길 때) 무조건 const T&를 씁니다.
 * 4. 함수 선언 순서: C++은 위에서 아래로 읽으므로, main()에서 호출할 함수는
 *    main() 위에 정의하거나 위쪽에 프로토타입(선언)을 적어줘야 합니다.
 * ============================================================================
 */

#include <cstdint>
#include <iostream>

// ----------------------------------------------------------------------------
// TODO 1: 두 정수의 값을 서로 바꾸는 swap_values 함수를 구현하세요.
// 주의: Pass by Reference(&)를 써야 main()의 원본 변수가 실제로 바뀝니다.
// ----------------------------------------------------------------------------
void swap_values(int& a, int& b) {
    // 여기에 작성 (임시 변수 temp 사용)
    (void)a;
    (void)b;
}

// ----------------------------------------------------------------------------
// TODO 2: 정수 n이 소수(Prime Number)인지 판별하는 is_prime 함수를 구현하세요.
// 조건:
//   - n <= 1 이면 false
//   - O(sqrt(n)) 시간복잡도로 검사 (i * i <= n)
// ----------------------------------------------------------------------------
bool is_prime(int64_t n) {
    // 여기에 작성
    (void)n;
    return false;
}

// ----------------------------------------------------------------------------
// TODO 3: 두 정수 a, b의 최대공약수(GCD)를 유클리드 호제법으로 구하세요.
// 힌트: while (b != 0) { int64_t r = a % b; a = b; b = r; }
// ----------------------------------------------------------------------------
int64_t compute_gcd(int64_t a, int64_t b) {
    // 여기에 작성
    (void)a;
    (void)b;
    return 0;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    // TODO 1 테스트
    int x = 10, y = 25;
    swap_values(x, y);
    std::cout << "after swap: x=" << x << ", y=" << y << '\n'; // 기대: x=25, y=10

    // TODO 2 테스트
    std::cout << std::boolalpha;
    std::cout << "is_prime(1): " << is_prime(1) << '\n';       // 기대: false
    std::cout << "is_prime(29): " << is_prime(29) << '\n';     // 기대: true
    std::cout << "is_prime(100): " << is_prime(100) << '\n';   // 기대: false

    // TODO 3 테스트
    std::cout << "gcd(48, 18): " << compute_gcd(48, 18) << '\n'; // 기대: 6

    return 0;
}
