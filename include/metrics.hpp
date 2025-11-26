#pragma once

#include "execution_report.hpp"
#include "limit_order_book.hpp"

#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace lob {

struct BookSnapshot {
    std::chrono::nanoseconds timestamp{0};
    std::optional<double> best_bid;
    std::optional<double> best_ask;
    double spread{0.0};
    std::int64_t depth_top3_bid{0};
    std::int64_t depth_top3_ask{0};
};

struct MetricsReport {
    std::string venue;
    std::size_t trade_count{0};
    std::int64_t total_traded_quantity{0};
    double total_notional{0.0};
    double average_fill_price{0.0};
    double average_spread{0.0};
    double max_spread{0.0};
    std::chrono::nanoseconds first_timestamp{0};
    std::chrono::nanoseconds last_timestamp{0};
    std::vector<BookSnapshot> snapshots;
};

class Metrics {
public:
    explicit Metrics(std::string venue);

    void record_trade(const ExecutionReport& report);
    void record_book_state(const LimitOrderBook& book, std::chrono::nanoseconds timestamp);
    MetricsReport finalize() const;

private:
    std::string venue_;
    std::size_t trade_count_{0};
    std::int64_t total_quantity_{0};
    double total_notional_{0.0};
    double cumulative_spread_{0.0};
    double max_spread_{0.0};
    std::chrono::nanoseconds first_ts_{0};
    std::chrono::nanoseconds last_ts_{0};
    std::vector<BookSnapshot> snapshots_;
};

} // namespace lob
