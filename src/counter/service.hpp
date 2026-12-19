#pragma once

#include <cstdint>
#include <memory>

namespace counter {

// Forward declaration: callers outside the `counter` domain cannot access
// `CounterRepository` directly and must go through `CounterService`.
class CounterRepository;

/// Business logic layer for the counter domain.
class CounterService {
public:
    /// Creates a CounterService backed by the default in-memory repository.
    CounterService();
    ~CounterService();

    CounterService(CounterService&&) noexcept;
    CounterService& operator=(CounterService&&) noexcept;
    CounterService(const CounterService&) = delete;
    CounterService& operator=(const CounterService&) = delete;

    /// Creates a CounterService with a custom repository (for unit tests or
    /// swapping storage backends inside the counter domain).
    static CounterService with_repository(std::unique_ptr<CounterRepository> repo);

    std::int32_t current_count() const;
    std::int32_t increment();
    std::int32_t decrement();
    std::int32_t reset();

private:
    explicit CounterService(std::unique_ptr<CounterRepository> repo);

    std::unique_ptr<CounterRepository> repo_;
};

} // namespace counter
