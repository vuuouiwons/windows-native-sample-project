#include "repository.hpp"

namespace counter {

InMemoryCounterRepository::InMemoryCounterRepository(std::int32_t initial)
    : count_(initial) {}

std::int32_t InMemoryCounterRepository::get() const {
    return count_;
}

void InMemoryCounterRepository::set(std::int32_t value) {
    count_ = value;
}

} // namespace counter
