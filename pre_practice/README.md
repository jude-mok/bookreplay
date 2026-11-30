# Low-Latency C++ 기초 문제집 (`pre_practice`)

영상 보면서 졸지 않고, **파일 하나씩 직접 코드 채우고 실행하면서** C++ 기본기부터 **Low-Latency(저지연) 핵심 개념**까지 몸으로 익히는 단계별 문제집입니다.

## 푸는 방법

1. `01`부터 순서대로 파일을 엽니다.
2. 파일 상단의 **[핵심 개념]** 설명과 짧은 예제를 읽습니다. (외우지 말고 감만 잡으세요.)
3. `TODO` 부분을 채웁니다.
4. 레포지토리 루트에서 아래 명령어로 컴파일 & 실행해서 모든 항목이 `[PASS]`가 되면 다음 단계로 넘어갑니다!

```bash
# 예시: 01번 풀고 실행하기
clang++ -std=c++20 -Wall -Wextra -Wpedantic pre_practice/01_basics_and_types.cpp -o build/01 && ./build/01
```

> 처음 파일을 열면 `TODO`가 비어 있어 `[FAIL]`이 뜨는 게 정상입니다.  
> 컴파일만 에러/경고 없이 바로 되도록 만들어 두었으니, 하나씩 채워가며 `[PASS]`로 바꿔보세요.  
> *(팁: 속도 측정(벤치마크) 비교가 들어있는 문제는 `-O2` 최적화를 켜고 실행하면 실제 성능 차이가 더 잘 보입니다!)*

---

## 10단계 커리큘럼

### Part 1. C++ 완전 기초 + Low-Latency 감각 잡기
- [ ] `01_basics_and_types.cpp` — 고정 크기 정수(`int64_t`), 메모리 크기(`sizeof`), 왜 `double` 대신 정수를 쓸까?
- [ ] `02_loops_and_timing.cpp` — 조건문/반복문 기초 + `std::chrono`로 내 코드 실행 시간(ns/us) 재보기
- [ ] `03_references_zero_copy.cpp` — 값 복사 vs 참조(`&`, `const &`), 복사 비용 0으로 줄이기

### Part 2. 메모리와 CPU 캐시 (Low-Latency의 핵심)
- [ ] `04_struct_and_memory_layout.cpp` — `struct` 기초 + 메모리 정렬(Alignment) & 패딩 줄이기
- [ ] `05_stack_vs_heap_reserve.cpp` — Stack vs Heap, `std::array` vs `std::vector::reserve()`
- [ ] `06_contiguous_vs_linked.cpp` — CPU 캐시 지역성(Cache Locality) & $O(1)$ Swap-and-Pop 트릭

### Part 3. Zero-Copy & 예측 가능한 코드
- [ ] `07_string_vs_string_view.cpp` — `std::string` 복사 vs `std::string_view` Zero-Copy 파싱
- [ ] `08_optional_no_exceptions.cpp` — 왜 저지연 C++은 `throw` 대신 `std::optional` / 상태 코드를 쓸까?
- [ ] `09_ring_buffer.cpp` — 힙 할당 없는 고정 크기 링 버퍼(Ring Buffer) & 비트마스크 트릭

### Part 4. 실전 최적화 & 벤치마크
- [ ] `10_cache_hot_cold_and_bench.cpp` — Hot/Cold 데이터 분리 + Branchless 기초 + 직접 속도 비교하기
