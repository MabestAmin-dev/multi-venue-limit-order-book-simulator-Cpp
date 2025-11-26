#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace lob {

enum class Side : std::uint8_t {
    Buy,
    Sell
};

enum class OrderKind : std::uint8_t {
    Limit,
    Market
};

struct Order {
    std::string order_id{};
    std::string venue{};
    Side side{Side::Buy};
    OrderKind kind{OrderKind::Limit};
    double price{0.0};
    std::int64_t quantity{0};
    std::chrono::nanoseconds timestamp{0};
};

std::string_view to_string(Side side) noexcept;
std::string_view to_string(OrderKind kind) noexcept;

} // namespace lob
