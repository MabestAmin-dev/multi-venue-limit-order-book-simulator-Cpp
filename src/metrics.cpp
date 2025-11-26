#include "metrics.hpp"

#include "limit_order_book.hpp"

#include <algorithm>

namespace lob {

Metrics::Metrics(std::string venue) : venue_(std::move(venue)) {}

void Metrics::record_trade(const ExecutionReport& report) {
    if (report.exec_type != ExecutionType::Trade) {
        return;
    }

    ++trade_count_;
    total_quantity_ += report.quantity;
    total_notional_ += report.price * static_cast<double>(report.quantity);

    if (first_ts_ == std::chrono::nanoseconds{0}) {
        first_ts_ = report.timestamp;
    }
    if (report.timestamp < first_ts_) {
        first_ts_ = report.timestamp;
    }
    if (report.timestamp > last_ts_) {
        last_ts_ = report.timestamp;
    }
}

void Metrics::record_book_state(const LimitOrderBook& book, std::chrono::nanoseconds timestamp) {
    const auto quote = book.best_quote();
    double spread = 0.0;
    if (quote.bid && quote.ask) {
        spread = *quote.ask - *quote.bid;
    }

    const auto bids = book.top_levels(Side::Buy, 3);
    const auto asks = book.top_levels(Side::Sell, 3);

    std::int64_t depth_bid = 0;
    for (const auto& level : bids) {
        depth_bid += level.aggregate_quantity;
    }
    std::int64_t depth_ask = 0;
    for (const auto& level : asks) {
        depth_ask += level.aggregate_quantity;
    }

    cumulative_spread_ += spread;
    max_spread_ = std::max(max_spread_, spread);

    if (first_ts_ == std::chrono::nanoseconds{0}) {
        first_ts_ = timestamp;
    }
    if (timestamp > last_ts_) {
        last_ts_ = timestamp;
    }

    snapshots_.push_back(BookSnapshot{
        .timestamp = timestamp,
        .best_bid = quote.bid,
        .best_ask = quote.ask,
        .spread = spread,
        .depth_top3_bid = depth_bid,
        .depth_top3_ask = depth_ask,
    });
}

MetricsReport Metrics::finalize() const {
    MetricsReport report;
    report.venue = venue_;
    report.trade_count = trade_count_;
    report.total_traded_quantity = total_quantity_;
    report.total_notional = total_notional_;

    if (total_quantity_ > 0) {
        report.average_fill_price = total_notional_ / static_cast<double>(total_quantity_);
    }

    if (!snapshots_.empty()) {
        report.average_spread = cumulative_spread_ / static_cast<double>(snapshots_.size());
        report.max_spread = max_spread_;
        report.snapshots = snapshots_;
    }

    report.first_timestamp = first_ts_;
    report.last_timestamp = last_ts_;

    return report;
}

} // namespace lob
