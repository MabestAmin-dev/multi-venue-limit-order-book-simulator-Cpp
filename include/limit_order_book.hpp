#pragma once

#include "execution_report.hpp"
#include "order.hpp"

#include <chrono>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace lob {

struct PriceLevelView {
    double price{0.0};
    std::int64_t aggregate_quantity{0};
};

struct BestQuote {
    std::optional<double> bid;
    std::optional<double> ask;
};

class LimitOrderBook {
public:
    explicit LimitOrderBook(std::string venue);

    const std::string& venue() const noexcept { return venue_; }

    std::vector<ExecutionReport> add_limit_order(const Order& order);
    std::vector<ExecutionReport> execute_market_order(const std::string& order_id, Side side, std::int64_t quantity, std::chrono::nanoseconds timestamp);
    std::optional<ExecutionReport> cancel_order(const std::string& order_id, std::chrono::nanoseconds timestamp);

    BestQuote best_quote() const;
    std::vector<PriceLevelView> top_levels(Side side, std::size_t depth) const;
    std::size_t order_count() const noexcept { return resting_orders_.size(); }

private:
    struct RestingOrder {
        std::string order_id;
        std::int64_t quantity;
        std::chrono::nanoseconds timestamp;
    };

    using LevelQueue = std::deque<RestingOrder>;
    using BidBook = std::map<double, LevelQueue, std::greater<double>>;
    using AskBook = std::map<double, LevelQueue, std::less<double>>;

    struct OrderLocator {
        Side side;
        double price;
    };

    std::vector<ExecutionReport> match_order(Side taker_side, double limit_price, std::int64_t& quantity, std::chrono::nanoseconds timestamp, const std::string& taker_order_id);
    void insert_limit_order(const Order& order, std::int64_t leaves_qty);

    BidBook bids_;
    AskBook asks_;
    std::unordered_map<std::string, OrderLocator> resting_orders_;
    std::string venue_;
};

} // namespace lob
