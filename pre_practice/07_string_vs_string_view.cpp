/*
 * ============================================================================
 * [07] std::string vs std::string_view — Zero-Copy 문자열 파싱
 * ============================================================================
 * 실행 방법:
 *   clang++ -std=c++20 -Wall -Wextra -Wpedantic pre_practice/07_string_vs_string_view.cpp -o build/07 && ./build/07
 *
 * [Low-Latency 핵심 개념: std::string_view (C++17~)]
 * - std::string::substr() : 부분 문자열을 새로 복사해서 만듦 -> 힙 할당 발생 가능!
 * - std::string_view      : 원본 문자열을 가리키는 (포인터 + 길이) 16바이트짜리 "창문(view)"!
 *   `sv.substr(0, pos)` 를 해도 메모리를 단 1바이트도 복사/할당하지 않습니다(Zero-Copy)!
 *
 * 주의할 점: string_view는 원본을 빌려 보는 것이므로, 원본 string이 사라진 뒤에 쓰면 안 됩니다.
 * ============================================================================
 */

#include <cstdint>
#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>

// ----------------------------------------------------------------------------
// TODO 1: "NVDA:12500:40" 같은 메시지에서 맨 앞 티커("NVDA")만 복사 없이 추출하세요.
// 조건: ':' 문자가 없으면 전체 sv를 그대로 리턴하세요.
// ----------------------------------------------------------------------------
std::string_view extract_ticker(std::string_view msg) {
    if (msg.find(":") == std::string_view::npos) return msg;
    return msg.substr(0,msg.find(":"));
}

// ----------------------------------------------------------------------------
// TODO 2: 숫자만으로 된 string_view (예: "12500")를 int64_t 정수로 직접 변환하세요.
// 왜 std::stoll 대신 직접 짤까?
//   std::stoll은 std::string을 요구하므로 string_view를 매번 복사해야 합니다!
// ----------------------------------------------------------------------------
std::int64_t parse_uint(std::string_view sv) {
    std::int64_t converted = 0;
    for (std::size_t i = 0; i < sv.size(); ++i) {
        converted = converted * 10 + (sv[i] - '0'); 
    }
    return converted;
}

// ----------------------------------------------------------------------------
// TODO 3: "TICK|100|200|300" 같은 문자열에서 구분자('|')가 몇 개 들어있는지 세세요.
// ----------------------------------------------------------------------------
int count_delimiter(std::string_view sv, char delim) {
    int count = 0;
    for (char c : sv) {
        if (c == delim) ++count;
    }
    return count;
}

int main() {
    int passed = 0;
    int total = 0;
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    check(extract_ticker("NVDA:12500:40") == "NVDA", "TODO 1-1: 콜론 앞 티커 추출");
    check(extract_ticker("AAPL") == "AAPL", "TODO 1-2: 콜론 없을 때 전체 반환");

    check(parse_uint("12500") == 12500LL, "TODO 2-1: 문자열 -> 정수 변환");
    check(parse_uint("0") == 0LL, "TODO 2-2: 0 변환");

    check(count_delimiter("ADD|1001|BUY|15000", '|') == 3, "TODO 3: 구분자 개수 세기");

    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    return 0;
}
