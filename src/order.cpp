#include "order.hpp"

namespace lob {

std::string_view to_string(Side side) noexcept {
    switch (side) {
    case Side::Buy:
        return "Buy";
    case Side::Sell:
        return "Sell";
    }
    return "Unknown";
}

std::string_view to_string(OrderKind kind) noexcept {
    switch (kind) {
    case OrderKind::Limit:
        return "Limit";
    case OrderKind::Market:
        return "Market";
    }
    return "Unknown";
}

} // namespace lob
