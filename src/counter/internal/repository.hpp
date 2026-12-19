#pragma once

#include <cstdint>

namespace counter {

/// Data access contract for storing and retrieving the counter value.
/// Kept in `src/counter/internal/` so other domains cannot include it directly.
class CounterRepository {
public:
    virtual ~CounterRepository() = default;
    virtual std::int32_t get() const = 0;
    virtual void set(std::int32_t value) = 0;
};

/// Simple in-memory implementation of CounterRepository.
class InMemoryCounterRepository final : public CounterRepository {
public:
    explicit InMemoryCounterRepository(std::int32_t initial = 0);

    std::int32_t get() const override;
    void set(std::int32_t value) override;

private:
    std::int32_t count_;
};

} // namespace counter
