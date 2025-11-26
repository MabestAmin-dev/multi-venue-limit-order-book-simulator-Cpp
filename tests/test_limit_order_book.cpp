#include "execution_report.hpp"
#include "limit_order_book.hpp"
#include "order.hpp"

#include <cassert>
#include <chrono>

using namespace std::chrono_literals;

int main() {
    using namespace lob;

    // Test matching between resting buy and incoming sell
    LimitOrderBook book("SIM");
    Order buy_order{
        .order_id = "B1",
        .venue = "SIM",
        .side = Side::Buy,
        .kind = OrderKind::Limit,
        .price = 100.0,
        .quantity = 10,
        .timestamp = 1ns,
    };

    auto reports = book.add_limit_order(buy_order);
    assert(reports.empty());
    assert(book.order_count() == 1);

    Order sell_order{
        .order_id = "S1",
        .venue = "SIM",
        .side = Side::Sell,
        .kind = OrderKind::Limit,
        .price = 99.0,
        .quantity = 7,
        .timestamp = 2ns,
    };

    auto trade_reports = book.add_limit_order(sell_order);
    assert(trade_reports.size() == 1);
    assert(trade_reports.front().quantity == 7);
    assert(trade_reports.front().price == 100.0);
    assert(book.order_count() == 1);

    // Partial fill leaves residual order
    Order sell_order_two{
        .order_id = "S2",
        .venue = "SIM",
        .side = Side::Sell,
        .kind = OrderKind::Limit,
        .price = 110.0,
        .quantity = 5,
        .timestamp = 3ns,
    };

    auto reports_two = book.add_limit_order(sell_order_two);
    assert(reports_two.empty());
    assert(book.order_count() == 2);

    Order buy_order_two{
        .order_id = "B2",
        .venue = "SIM",
        .side = Side::Buy,
        .kind = OrderKind::Limit,
        .price = 112.0,
        .quantity = 12,
        .timestamp = 4ns,
    };

    auto trade_reports_two = book.add_limit_order(buy_order_two);
    assert(trade_reports_two.size() == 1);
    assert(trade_reports_two.front().quantity == 5);
    assert(book.top_levels(Side::Buy, 1).front().price == 112.0);

    // Cancel resting buy order
    auto cancel_report = book.cancel_order("B1", 5ns);
    assert(cancel_report);
    assert(cancel_report->exec_type == ExecutionType::Cancel);
    assert(book.order_count() == 1);

    return 0;
}
