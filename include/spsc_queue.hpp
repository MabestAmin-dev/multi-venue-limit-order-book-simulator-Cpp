#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

namespace lob {

// Simple lock-free single-producer single-consumer ring buffer.
template <typename T>
class SpscQueue {
public:
    explicit SpscQueue(std::size_t capacity_power_of_two)
        : capacity_(validate_capacity(capacity_power_of_two)), mask_(capacity_ - 1), buffer_(capacity_) {}

    bool push(const T& value) {
        const auto head = head_.load(std::memory_order_relaxed);
        const auto next_head = increment(head);
        if (next_head == tail_.load(std::memory_order_acquire)) {
            return false; // queue full
        }
        buffer_[index(head)] = value;
        head_.store(next_head, std::memory_order_release);
        return true;
    }

    bool push(T&& value) {
        const auto head = head_.load(std::memory_order_relaxed);
        const auto next_head = increment(head);
        if (next_head == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        buffer_[index(head)] = std::move(value);
        head_.store(next_head, std::memory_order_release);
        return true;
    }

    bool pop(T& out) {
        const auto tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire)) {
            return false; // queue empty
        }
        auto& slot = buffer_[index(tail)];
        out = std::move(*slot);
        slot.reset();
        tail_.store(increment(tail), std::memory_order_release);
        return true;
    }

    bool empty() const noexcept {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }

    std::size_t capacity() const noexcept { return capacity_; }

private:
    static std::size_t validate_capacity(std::size_t requested) {
        if (requested < 2 || (requested & (requested - 1)) != 0) {
            throw std::invalid_argument("SpscQueue capacity must be a power of two and >= 2");
        }
        return requested;
    }

    std::size_t increment(std::size_t index) const noexcept { return (index + 1) & mask_; }
    std::size_t index(std::size_t idx) const noexcept { return idx & mask_; }

    const std::size_t capacity_;
    const std::size_t mask_;
    std::vector<std::optional<T>> buffer_;
    alignas(64) std::atomic<std::size_t> head_{0};
    alignas(64) std::atomic<std::size_t> tail_{0};
};

} // namespace lob
