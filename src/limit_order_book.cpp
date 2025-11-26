#include "limit_order_book.hpp"

#include <algorithm>
#include <limits>

namespace lob {

LimitOrderBook::LimitOrderBook(std::string venue) : venue_(std::move(venue)) {}

std::vector<ExecutionReport> LimitOrderBook::add_limit_order(const Order& order) {
    std::vector<ExecutionReport> reports;
    if (order.kind != OrderKind::Limit || order.quantity <= 0) {
        return reports;
    }

    std::int64_t leaves = order.quantity;
    const double limit_price = order.price;
    auto trade_reports = match_order(order.side, limit_price, leaves, order.timestamp, order.order_id);
    reports.insert(reports.end(), trade_reports.begin(), trade_reports.end());

    if (leaves > 0) {
        insert_limit_order(order, leaves);
    }

    return reports;
}

std::vector<ExecutionReport> LimitOrderBook::execute_market_order(const std::string& order_id, Side side, std::int64_t quantity, std::chrono::nanoseconds timestamp) {
    std::vector<ExecutionReport> reports;
    if (quantity <= 0) {
        return reports;
    }

    const double limit_price = side == Side::Buy ? std::numeric_limits<double>::max()
                                                : std::numeric_limits<double>::lowest();
    auto trade_reports = match_order(side, limit_price, quantity, timestamp, order_id);
    reports.insert(reports.end(), trade_reports.begin(), trade_reports.end());
    return reports;
}

std::optional<ExecutionReport> LimitOrderBook::cancel_order(const std::string& order_id, std::chrono::nanoseconds timestamp) {
    auto it = resting_orders_.find(order_id);
    if (it == resting_orders_.end()) {
        return std::nullopt;
    }

    const auto [side, price] = it->second;
    if (side == Side::Buy) {
        auto level_it = bids_.find(price);
        if (level_it == bids_.end()) {
            resting_orders_.erase(it);
            return std::nullopt;
        }
        auto& queue = level_it->second;
        for (auto q_it = queue.begin(); q_it != queue.end(); ++q_it) {
            if (q_it->order_id == order_id) {
                ExecutionReport report;
                report.order_id = order_id;
                report.venue = venue_;
                report.exec_type = ExecutionType::Cancel;
                report.liquidity = LiquidityFlag::Maker;
                report.quantity = q_it->quantity;
                report.leaves_quantity = 0;
                report.price = price;
                report.timestamp = timestamp;
                queue.erase(q_it);
                resting_orders_.erase(it);
                if (queue.empty()) {
                    bids_.erase(level_it);
                }
                return report;
            }
        }
    } else {
        auto level_it = asks_.find(price);
        if (level_it == asks_.end()) {
            resting_orders_.erase(it);
            return std::nullopt;
        }
        auto& queue = level_it->second;
        for (auto q_it = queue.begin(); q_it != queue.end(); ++q_it) {
            if (q_it->order_id == order_id) {
                ExecutionReport report;
                report.order_id = order_id;
                report.venue = venue_;
                report.exec_type = ExecutionType::Cancel;
                report.liquidity = LiquidityFlag::Maker;
                report.quantity = q_it->quantity;
                report.leaves_quantity = 0;
                report.price = price;
                report.timestamp = timestamp;
                queue.erase(q_it);
                resting_orders_.erase(it);
                if (queue.empty()) {
                    asks_.erase(level_it);
                }
                return report;
            }
        }
    }

    resting_orders_.erase(it);
    return std::nullopt;
}

BestQuote LimitOrderBook::best_quote() const {
    BestQuote quote;
    if (!bids_.empty()) {
        quote.bid = bids_.begin()->first;
    }
    if (!asks_.empty()) {
        quote.ask = asks_.begin()->first;
    }
    return quote;
}

std::vector<PriceLevelView> LimitOrderBook::top_levels(Side side, std::size_t depth) const {
    std::vector<PriceLevelView> result;
    result.reserve(depth);
    if (depth == 0) {
        return result;
    }

    if (side == Side::Buy) {
        std::size_t count = 0;
        for (const auto& [price, queue] : bids_) {
            std::int64_t agg = 0;
            for (const auto& resting : queue) {
                agg += resting.quantity;
            }
            result.push_back(PriceLevelView{price, agg});
            if (++count >= depth) {
                break;
            }
        }
    } else {
        std::size_t count = 0;
        for (const auto& [price, queue] : asks_) {
            std::int64_t agg = 0;
            for (const auto& resting : queue) {
                agg += resting.quantity;
            }
            result.push_back(PriceLevelView{price, agg});
            if (++count >= depth) {
                break;
            }
        }
    }
    return result;
}

std::vector<ExecutionReport> LimitOrderBook::match_order(
    Side taker_side,
    double limit_price,
    std::int64_t& quantity,
    std::chrono::nanoseconds timestamp,
    const std::string& taker_order_id) {

    std::vector<ExecutionReport> reports;
    if (quantity <= 0) {
        return reports;
    }

    auto& book = taker_side == Side::Buy ? asks_ : bids_;

    const auto price_is_acceptable = [&](double resting_price) {
        if (taker_side == Side::Buy) {
            return limit_price >= resting_price;
        }
        return limit_price <= resting_price;
    };

    while (quantity > 0 && !book.empty()) {
        auto best_it = book.begin();
        const double resting_price = best_it->first;
        if (!price_is_acceptable(resting_price)) {
            break;
        }

        auto& queue = best_it->second;
        while (quantity > 0 && !queue.empty()) {
            auto& resting = queue.front();
            const std::int64_t fill_qty = std::min(quantity, resting.quantity);
            quantity -= fill_qty;
            resting.quantity -= fill_qty;

            ExecutionReport report;
            report.order_id = taker_order_id;
            report.contra_order_id = resting.order_id;
            report.venue = venue_;
            report.exec_type = ExecutionType::Trade;
            report.liquidity = LiquidityFlag::Taker;
            report.price = resting_price;
            report.quantity = fill_qty;
            report.leaves_quantity = quantity;
            report.timestamp = timestamp;
            reports.push_back(report);

            if (resting.quantity == 0) {
                resting_orders_.erase(resting.order_id);
                queue.pop_front();
            }
        }

        if (queue.empty()) {
            book.erase(best_it);
        }
    }

    return reports;
}

void LimitOrderBook::insert_limit_order(const Order& order, std::int64_t leaves_qty) {
    RestingOrder resting{order.order_id, leaves_qty, order.timestamp};
    if (order.side == Side::Buy) {
        auto& queue = bids_[order.price];
        queue.push_back(resting);
    } else {
        auto& queue = asks_[order.price];
        queue.push_back(resting);
    }
    resting_orders_[order.order_id] = OrderLocator{order.side, order.price};
}

} // namespace lob
