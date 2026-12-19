#include "counter/service.hpp"
#include "repository.hpp"

#include <cstdint>
#include <iostream>
#include <memory>

namespace {

int failures = 0;

void expect_eq(std::int32_t actual, std::int32_t expected, const char* expr) {
    if (actual != expected) {
        std::cerr << "FAIL: " << expr << " -> got " << actual << ", expected " << expected << "\n";
        ++failures;
    }
}

void test_increment_decrement_and_reset() {
    auto repo = std::make_unique<counter::InMemoryCounterRepository>(0);
    auto service = counter::CounterService::with_repository(std::move(repo));

    expect_eq(service.current_count(), 0, "initial current_count()");
    expect_eq(service.increment(), 1, "first increment()");
    expect_eq(service.increment(), 2, "second increment()");
    expect_eq(service.decrement(), 1, "decrement()");
    expect_eq(service.reset(), 0, "reset()");
    expect_eq(service.current_count(), 0, "current_count() after reset");
}

void test_default_constructor() {
    counter::CounterService service;
    expect_eq(service.current_count(), 0, "default current_count()");
    expect_eq(service.decrement(), -1, "decrement below zero");
    expect_eq(service.reset(), 0, "reset from negative");
}

} // namespace

int main() {
    test_increment_decrement_and_reset();
    test_default_constructor();

    if (failures == 0) {
        std::cout << "All counter_service_test checks passed.\n";
        return 0;
    }

    std::cerr << failures << " test check(s) failed.\n";
    return 1;
}
