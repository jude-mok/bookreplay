/*
 * ============================================================================
 * [09] 힙 할당 없는 Ring Buffer (원형 큐) & 비트마스크 트릭
 * ============================================================================
 * 실행 방법:
 *   clang++ -std=c++20 -Wall -Wextra -Wpedantic pre_practice/09_ring_buffer.cpp
 * -o build/09 && ./build/09
 *
 * [Low-Latency 핵심 개념: Ring Buffer (Circular Buffer)]
 * 거래소 네트워크 패킷이나 로그를 받을 때 std::queue를 쓰면 내부에서 동적
 * 할당이 계속 일어납니다. 대신 고정 크기 배열(std::array)을 원형으로 빙글빙글
 * 돌려 쓰면 힙 할당 0번 + 캐시 친화적 + 예측 가능한 속도로 데이터를 주고받을 수
 * 있습니다!
 *
 * [보너스 비트 연산 트릭]
 * 버퍼 크기 N이 2의 거듭제곱(예: 8, 16, 1024)일 때,
 *   `(idx + 1) % 8`  대신  `(idx + 1) & 7`  (즉 `& (N - 1)`) 로 쓰면
 *   CPU에서 느린 나눗셈 명령어 없이 1사이클 비트 연산으로 끝납니다!
 * ============================================================================
 */

#include <array>
#include <cstdint>
#include <iostream>
#include <optional>

class RingBuffer {
public:
  static constexpr std::size_t Capacity = 8; // 2의 거듭제곱!

  bool empty() const { return count_ == 0; }
  bool full() const { return count_ == Capacity; }
  std::size_t size() const { return count_; }

  // ------------------------------------------------------------------------
  // TODO 1: 버퍼 뒤(tail_)에 val을 넣고 true를 리턴하세요.
  // 조건: 이미 꽉 찼으면(full()) 넣지 말고 false 리턴.
  // ------------------------------------------------------------------------
  bool push(int64_t val) {
    if (full()) return false;
    buffer_[tail_] = val;
    tail_ = (tail_ + 1) & (Capacity - 1);
    ++count_;
    return true;
  }

  // ------------------------------------------------------------------------
  // TODO 2: 버퍼 맨 앞(head_) 값을 꺼내서 리턴하세요.
  // 조건: 비어 있으면(empty()) std::nullopt 리턴.
  // ------------------------------------------------------------------------
  std::optional<std::int64_t> pop() {
    if (empty()) return std::nullopt;
    const std::int64_t return_val = buffer_[head_];
    head_ = (head_ + 1) & (Capacity - 1);
    --count_;
    return return_val;
  }

private:
  std::array<int64_t, Capacity> buffer_{};
  std::size_t head_ = 0;  // 꺼낼 위치
  std::size_t tail_ = 0;  // 넣을 위치
  std::size_t count_ = 0; // 현재 들어있는 개수
};

int main() {
  int passed = 0;
  int total = 0;
  auto check = [&](bool ok, const char* name) {
    ++total;
    if (ok) ++passed;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
  };

  RingBuffer rb;
  check(rb.empty() && !rb.pop().has_value(), "TODO 0: 빈 버퍼 pop 시 nullopt");

  // 8칸 꽉 채우기
  bool all_pushed = true;
  for (int i = 1; i <= 8; ++i) {
    if (!rb.push(i * 10)) all_pushed = false;
  }
  check(all_pushed && rb.full() && !rb.push(999),
        "TODO 1: 8칸 채운 뒤 9번째는 실패");

  // 3개 꺼낸 뒤 다시 3개 넣기 (원형으로 한 바퀴 돌아가는지 테스트!)
  auto p1 = rb.pop();
  auto p2 = rb.pop();
  auto p3 = rb.pop();
  check(p1 == 10 && p2 == 20 && p3 == 30 && rb.size() == 5,
        "TODO 2-1: FIFO 순서대로 꺼내기");

  bool wrap_ok = rb.push(90) && rb.push(100) && rb.push(110);
  check(wrap_ok && rb.full(), "TODO 2-2: 앞 빈 공간으로 빙글 돌아 다시 채우기");

  auto p4 = rb.pop();
  check(p4 == 40, "TODO 2-3: 다음 꺼낼 값은 40");

  std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
  return 0;
}
