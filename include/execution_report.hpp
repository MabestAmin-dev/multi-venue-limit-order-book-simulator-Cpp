#pragma once

#include "order.hpp"

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace lob {

enum class LiquidityFlag : std::uint8_t {
    Maker,
    Taker
};

enum class ExecutionType : std::uint8_t {
    Trade,
    Cancel,
    Reject
};

struct ExecutionReport {
    std::string order_id{};
    std::string contra_order_id{};
    std::string venue{};
    ExecutionType exec_type{ExecutionType::Trade};
    LiquidityFlag liquidity{LiquidityFlag::Maker};
    double price{0.0};
    std::int64_t quantity{0};
    std::int64_t leaves_quantity{0};
    std::chrono::nanoseconds timestamp{0};
};

std::string_view to_string(ExecutionType type) noexcept;
std::string_view to_string(LiquidityFlag flag) noexcept;

} // namespace lob
