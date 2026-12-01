/*
 * ============================================================================
 * [11] C++ OOP 핵심 — class 캡슐화, 초기화 리스트, 상속 & virtual (Hot Path 관점)
 * ============================================================================
 * 실행 방법:
 *   clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic pre_practice/11_oop_class_and_virtual.cpp -o build/11 && ./build/11
 *
 * [Java 개발자가 C++ OOP에서 꼭 알아야 할 4가지]
 * 1. class 기본 접근 제어자는 private (struct는 public).
 *    멤버 변수 이름은 Google 스타일로 뒤에 언더스코어(_)를 붙입니다 (예: balance_).
 * 2. 생성자 초기화 리스트 (Member Initializer List):
 *      Account(int64_t initial) : balance_(initial) {}
 *    생성자 본문에서 대입하는 대신 ':' 뒤에 바로 초기화하는 게 C++ 표준(복사/재대입 방지).
 * 3. const 멤버 함수:
 *      int64_t balance() const { return balance_; }
 *    함수 뒤에 const를 붙이면 "이 메서드는 객체 내부 상태를 바꾸지 않는다"는 약속!
 *    const Account& 로 받은 객체에서는 const 멤버 함수만 호출할 수 있습니다.
 * 4. virtual & override:
 *    - Java는 모든 메서드가 기본 virtual이지만, C++은 기본이 non-virtual(정적 바인딩)입니다.
 *    - 부모 포인터/참조로 자식의 오버라이딩된 함수를 부르려면 부모에 `virtual`, 자식에 `override` 필수!
 *    - 상속을 쓰는 부모 클래스는 소멸자도 반드시 `virtual ~Base() = default;` 로 선언해야 메모리 누수 방지.
 * ============================================================================
 */

#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

// ----------------------------------------------------------------------------
// TODO 1: Position 클래스를 완성하세요 (기본 캡슐화 + 초기화 리스트 + const 메서드)
// 요구사항:
//   - private 멤버: int64_t qty_ (보유 수량, 기본값 0), int64_t avg_price_ (평단가, 기본값 0)
//   - 생성자: Position(int64_t qty, int64_t avg_price) -> 초기화 리스트로 멤버 초기화
//   - 메서드:
//     1) void add_fill(int64_t fill_qty) -> qty_ 에 fill_qty 를 더함
//     2) int64_t qty() const             -> qty_ 리턴
//     3) int64_t notional() const        -> qty_ * avg_price_ 리턴
// ----------------------------------------------------------------------------
class Position {
public:
    Position(int64_t qty, int64_t avg_price)
        : qty_(0), avg_price_(0) {
        // TODO: 위 초기화 리스트에서 qty_(qty), avg_price_(avg_price)로 고치세요!
        (void)qty;
        (void)avg_price;
    }

    void add_fill(int64_t fill_qty) {
        // TODO: qty_ 에 fill_qty 더하기
        (void)fill_qty;
    }

    int64_t qty() const {
        return qty_;
    }

    int64_t notional() const {
        // TODO: qty_ * avg_price_ 리턴
        return 0;
    }

private:
    int64_t qty_;
    int64_t avg_price_;
};

// ----------------------------------------------------------------------------
// TODO 2: 상속 & virtual / override (다형성)
// FeeModel(부모)을 상속받는 MakerFee, TakerFee 클래스를 완성하세요.
//   - MakerFee: 거래 금액(notional)의 0% (리턴 0)
//   - TakerFee: 거래 금액(notional)의 0.05% -> notional * 5 / 10000 리턴
// 주의: 자식 클래스 메서드 뒤에 반드시 `override` 키워드를 붙이세요!
// ----------------------------------------------------------------------------
class FeeModel {
public:
    virtual ~FeeModel() = default; // 상속용 부모 클래스는 virtual 소멸자 필수!
    virtual int64_t calc_fee(int64_t notional) const = 0; // 순수 가상 함수 (= Java interface)
};

class MakerFee : public FeeModel {
public:
    int64_t calc_fee(int64_t notional) const override {
        // TODO: 0 리턴
        (void)notional;
        return -1;
    }
};

class TakerFee : public FeeModel {
public:
    int64_t calc_fee(int64_t notional) const override {
        // TODO: notional * 5 / 10000 리턴
        (void)notional;
        return -1;
    }
};

// ----------------------------------------------------------------------------
// TODO 3: 부모 참조(const FeeModel&)로 받아 다형성 호출하기
// 어떤 자식(MakerFee / TakerFee)이 들어오든 model.calc_fee(notional)을 호출해 리턴하세요.
// ----------------------------------------------------------------------------
int64_t compute_fee(const FeeModel& model, int64_t notional) {
    (void)model;
    (void)notional;
    return -1;
}

int main() {
    int passed = 0;
    int total = 0;
    auto check = [&](bool ok, const char* name) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    };

    // TODO 1 테스트
    Position pos(100, 5000);
    pos.add_fill(50);
    check(pos.qty() == 150 && pos.notional() == 750000LL,
          "TODO 1: Position 캡슐화 + 초기화 리스트 + const 메서드");

    // TODO 2 & 3 테스트 (다형성)
    MakerFee maker;
    TakerFee taker;
    check(compute_fee(maker, 1000000LL) == 0LL,
          "TODO 2-1: MakerFee virtual/override (0원)");
    check(compute_fee(taker, 1000000LL) == 500LL,
          "TODO 2-2: TakerFee virtual/override (500원)");

    // 참고: std::unique_ptr<FeeModel> 로 부모 포인터 벡터에 자식들을 함께 보관하는 실무 패턴
    std::vector<std::unique_ptr<FeeModel>> models;
    models.push_back(std::make_unique<MakerFee>());
    models.push_back(std::make_unique<TakerFee>());
    check(models[0]->calc_fee(200000LL) == 0LL && models[1]->calc_fee(200000LL) == 100LL,
          "TODO 3: unique_ptr<Base> 다형성 호출 확인");

    std::cout << "\n결과: " << passed << " / " << total << " 통과\n";
    return 0;
}
