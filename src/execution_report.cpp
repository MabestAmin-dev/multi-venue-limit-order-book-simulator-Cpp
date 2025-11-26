#include "execution_report.hpp"

namespace lob {

std::string_view to_string(ExecutionType type) noexcept {
    switch (type) {
    case ExecutionType::Trade:
        return "Trade";
    case ExecutionType::Cancel:
        return "Cancel";
    case ExecutionType::Reject:
        return "Reject";
    }
    return "Unknown";
}

std::string_view to_string(LiquidityFlag flag) noexcept {
    switch (flag) {
    case LiquidityFlag::Maker:
        return "Maker";
    case LiquidityFlag::Taker:
        return "Taker";
    }
    return "Unknown";
}

} // namespace lob
