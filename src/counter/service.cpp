#include "counter/service.hpp"
#include "repository.hpp"

#include <utility>

namespace counter {

CounterService::CounterService()
    : CounterService(std::make_unique<InMemoryCounterRepository>(0)) {}

CounterService::CounterService(std::unique_ptr<CounterRepository> repo)
    : repo_(std::move(repo)) {}

CounterService::~CounterService() = default;
CounterService::CounterService(CounterService&&) noexcept = default;
CounterService& CounterService::operator=(CounterService&&) noexcept = default;

CounterService CounterService::with_repository(std::unique_ptr<CounterRepository> repo) {
    return CounterService(std::move(repo));
}

std::int32_t CounterService::current_count() const {
    return repo_->get();
}

std::int32_t CounterService::increment() {
    const auto next = repo_->get() + 1;
    repo_->set(next);
    return next;
}

std::int32_t CounterService::decrement() {
    const auto next = repo_->get() - 1;
    repo_->set(next);
    return next;
}

std::int32_t CounterService::reset() {
    repo_->set(0);
    return 0;
}

} // namespace counter
