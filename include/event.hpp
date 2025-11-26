#pragma once

#include "order.hpp"

#include <chrono>
#include <optional>
#include <string>

namespace lob {

enum class EventType : std::uint8_t {
    AddOrder,
    CancelOrder,
    MarketOrder,
    EndOfStream
};

struct OrderEvent {
    EventType type{EventType::AddOrder};
    Order order{};
    std::optional<std::string> cancel_order_id{};
    std::chrono::nanoseconds ingest_timestamp{0};
};

} // namespace lob
