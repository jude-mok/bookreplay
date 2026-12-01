# Low-Latency C++ Foundations (`pre_practice`)

A progression of self-contained C++20 exercises designed to build core systems programming and low-latency engineering fundamentals before implementing the BookReplay order book and market data replay engine.

Each exercise includes self-checking unit assertions (`[PASS]` / `[FAIL]`) and, where relevant, `std::chrono` microbenchmarks comparing memory and execution trade-offs.

## Build & Run

From the repository root (tested with Apple Clang on macOS / `-std=c++20`):

```bash
mkdir -p build
clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic pre_practice/01_basics_and_types.cpp -o build/01 && ./build/01
```

> Enable `-O2` when running benchmark-focused exercises (`03`, `05`, `06`, `10`, `11`) to observe compiler optimizations and realistic latency differences.

---

## Curriculum

### Part 1. Fundamentals & Latency Measurement
- [x] `01_basics_and_types.cpp` — Fixed-width integers (`int64_t`), `sizeof`, integer overflow prevention, and fixed-point representation vs. `double`
- [x] `02_loops_and_timing.cpp` — Control flow, range-based loops, and nanosecond timing with `std::chrono::steady_clock`
- [x] `03_references_zero_copy.cpp` — Pass-by-value vs. references (`&`, `const &`) and zero-copy benchmarking

### Part 2. Memory Layout & CPU Cache Efficiency
- [x] `04_struct_and_memory_layout.cpp` — `struct` design, alignment, padding minimization, and 64-byte cache line packing
- [x] `05_stack_vs_heap_reserve.cpp` — Stack (`std::array`) vs. heap allocation and eliminating reallocations with `std::vector::reserve()`
- [x] `06_contiguous_vs_linked.cpp` — Cache locality (`std::vector` vs. `std::list` traversal benchmark) and $O(1)$ swap-and-pop removal

### Part 3. Zero-Copy Parsing & Predictable Execution
- [ ] `07_string_vs_string_view.cpp` — Zero-copy tokenization and integer parsing with `std::string_view`
- [ ] `08_optional_no_exceptions.cpp` — Deterministic error handling without exceptions using `std::optional`
- [ ] `09_ring_buffer.cpp` — Allocation-free fixed-size circular buffer (`std::array`) and power-of-two bitmask indexing

### Part 4. Data-Oriented Optimization & C++ OOP
- [ ] `10_cache_hot_cold_and_bench.cpp` — Hot/cold data separation, branchless arithmetic, and cache efficiency benchmarks
- [ ] `11_oop_class_and_virtual.cpp` — Encapsulation, member initializer lists, `const` correctness, and virtual dispatch trade-offs on the hot path
