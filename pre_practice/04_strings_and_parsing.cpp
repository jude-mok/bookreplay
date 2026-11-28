/*
 * ============================================================================
 * [04] std::string, Parsing & std::stringstream
 * ============================================================================
 * 컴파일 & 실행:
 *   clang++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined 04_strings_and_parsing.cpp -o 04_out && ./04_out
 *
 * [Python str / Java String -> C++ std::string 핵심 차이]
 * 1. Mutable: C++ std::string은 제자리 수정이 가능합니다 (s[0] = 'X'; s.push_back('!');).
 * 2. 길이/부분문자열: s.size(), s.substr(start_idx, length)
 *    주의! Python s[a:b]가 아니라 (시작인덱스, 길이)입니다!
 * 3. 숫자 변환: std::stoi("123"), std::stoll("5000000000"), std::to_string(42)
 * 4. split() 대체: C++엔 s.split(',')가 없으므로 <sstream>의 std::stringstream +
 *    std::getline(ss, token, ',') 패턴을 코테에서 외워두고 씁니다.
 * ============================================================================
 */

#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: 문자열 s가 팰린드롬(앞뒤가 똑같은 문자열)인지 판별하세요.
// 힌트: 투 포인터 (left = 0, right = s.size() - 1) 사용
// 예시: "racecar" -> true, "hello" -> false
// ----------------------------------------------------------------------------
bool is_palindrome(const std::string& s) {
    // 여기에 작성
    (void)s;
    return false;
}

// ----------------------------------------------------------------------------
// TODO 2: 구분자(delimiter) 기준으로 문자열을 쪼개 vector<string>로 리턴하세요.
// (Python의 line.split(delim) 직접 구현하기!)
// 힌트:
//   std::stringstream ss(line);
//   std::string token;
//   while (std::getline(ss, token, delim)) { ... }
// 예시: split("BUY,10050,25", ',') -> {"BUY", "10050", "25"}
// ----------------------------------------------------------------------------
std::vector<std::string> split(const std::string& line, char delim) {
    // 여기에 작성
    (void)line;
    (void)delim;
    return {};
}

// ----------------------------------------------------------------------------
// TODO 3: "BUY,10050,25" 같은 주문 CSV 문자열에서
// 가격(price) * 수량(qty) 총액(int64_t)을 계산해 리턴하세요.
// 힌트: TODO 2의 split() + std::stoll() 활용!
// ----------------------------------------------------------------------------
int64_t calc_order_notional(const std::string& csv_line) {
    // 여기에 작성
    (void)csv_line;
    return 0;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::cout << std::boolalpha;
    std::cout << "racecar: " << is_palindrome("racecar") << '\n'; // 기대: true
    std::cout << "hello: " << is_palindrome("hello") << '\n';     // 기대: false

    auto tokens = split("BUY,10050,25", ',');
    std::cout << "tokens (" << tokens.size() << "): ";
    for (const auto& t : tokens) {
        std::cout << "[" << t << "] ";
    }
    std::cout << '\n';

    // 기대 출력: 251250
    std::cout << "notional: " << calc_order_notional("BUY,10050,25") << '\n';

    return 0;
}
