/*
 * ============================================================================
 * [02] 조건문/반복문 기초 + std::chrono로 내 코드 속도(나노초) 재보기
 * ============================================================================
 * 실행 방법:
 *   clang++ -std=c++20 -Wall -Wextra -Wpedantic pre_practice/02_loops_and_timing.cpp -o build/02 && ./build/02
 *
 * [핵심 개념]
 * 1. Range-for 루프:
 *      for (int64_t x : nums) { ... }
 *    배열(std::vector)의 원소를 처음부터 끝까지 하나씩 꺼내 쓸 때 가장 깔끔한 문법입니다.
 *
 * 2. Low-Latency의 제1원칙: "추측하지 말고 측정하라(Measure, don't guess)"
 *    C++에서는 `<chrono>`의 `std::chrono::steady_clock` 으로 코드 실행 시간을 잽니다.
 *      auto start = std::chrono::steady_clock::now();
 *      // ... 측정할 작업 ...
 *      auto end = std::chrono::steady_clock::now();
 *      auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
 * ============================================================================
 */

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: 지연 시간(latency_us, 마이크로초)에 따라 등급을 리턴하세요.
//   - latency_us < 10    -> "ULTRA_FAST"
//   - latency_us <= 100  -> "FAST"
//   - 그 외              -> "SLOW"
// ----------------------------------------------------------------------------
std::string classify_latency(int64_t latency_us) {
    if(latency_us < 10) return "ULTRA_FAST";
    else if(latency_us <= 100) return "FAST";
    return "SLOW";
}

// ----------------------------------------------------------------------------
// TODO 2: 배열(values)의 모든 원소를 더한 합계를 리턴하세요.
// ----------------------------------------------------------------------------
int64_t sum_values(const std::vector<int64_t>& values) {
    /*
    *size_t length = values.size();
    *int64_t sum = 0;
    *for(size_t i = 0; i < length; i++){
    *    sum += static_cast<int64_t>(values[i]);
    *}
    *return sum;
    *better way on the bottom
    */
    std::int64_t sum = 0;
    for(std::int64_t value : values){
        sum += value;
    }
    return sum;
}

// ----------------------------------------------------------------------------
// TODO 3: 지연 시간 기록(latencies_ns) 중 기준치(limit_ns)를 초과(> limit_ns)한
// 스파이크(이상 지연)가 몇 번 있었는지 개수를 세세요.
// ----------------------------------------------------------------------------
int count_spikes(const std::vector<int64_t>& latencies_ns, std::int64_t limit_ns) {
    int count = 0;
    for(std::int64_t latency : latencies_ns){
        if(latency > limit_ns) count += 1;
    }
    return count;
}

// ----------------------------------------------------------------------------
// TODO 4: 1부터 n까지의 합을 구하는 루프를 실행하고,
// 걸린 시간(나노초, int64_t)이 0 이상으로 정상 측정되도록 chrono 코드를 채우세요.
// 참고: volatile sink 는 컴파일러가 루프를 통째로 지워버리는 걸 막기 위한 장치입니다.
// ----------------------------------------------------------------------------
int64_t measure_loop_ns(int n) {
    auto start = std::chrono::steady_clock::now();

    volatile int64_t sink = 0;
    int64_t acc = 0;
    for (int i = 1; i <= n; ++i) {
        acc += i;
    }
    sink = acc;
    (void)sink;

    auto end = std::chrono::steady_clock::now();
    // TODO: end - start 를 std::chrono::nanoseconds 로 변환한 .count() 를 리턴하세요.
    auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    return elapsed;
}

int main() {
    auto start = std::chrono::steady_clock::now();
    int passed = 0;
    int total = 0;
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    check(classify_latency(3) == "ULTRA_FAST", "TODO 1-1: 3us -> ULTRA_FAST");
    check(classify_latency(50) == "FAST", "TODO 1-2: 50us -> FAST");
    check(classify_latency(250) == "SLOW", "TODO 1-3: 250us -> SLOW");

    check(sum_values({10, 20, 30, 40}) == 100LL, "TODO 2-1: 배열 합계");
    check(sum_values({}) == 0LL, "TODO 2-2: 빈 배열 합계 0");

    check(count_spikes({120, 450, 90, 1000, 300}, 300) == 2, "TODO 3: 300ns 초과 스파이크 개수");

    int64_t elapsed = measure_loop_ns(100000);
    std::cout << "[참고] 10만 번 덧셈 루프 실행 시간: " << elapsed << " ns\n";
    check(elapsed >= 0, "TODO 4: chrono로 나노초 측정하기");
    auto end = std::chrono::steady_clock::now();
    auto elapsed_time = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    std::cout << "걸린 시간 = " << elapsed_time << " nano seconds\n";
    return 0;
}
