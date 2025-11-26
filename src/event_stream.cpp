#include "event_stream.hpp"

#include "event.hpp"
#include "order.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string cell;
    while (std::getline(ss, cell, ',')) {
        fields.push_back(cell);
    }
    return fields;
}

} // namespace

namespace lob {

std::vector<OrderEvent> EventStream::from_csv(const std::string& file_path) {
    std::ifstream input(file_path);
    if (!input.is_open()) {
        throw std::runtime_error("Failed to open events file: " + file_path);
    }

    std::vector<OrderEvent> events;
    std::string line;
    bool first_line = true;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        if (first_line) {
            first_line = false;
            if (line.find("timestamp") != std::string::npos) {
                // Skip header row
                continue;
            }
        }

        const auto fields = split_csv_line(line);
        if (fields.size() < 7) {
            continue;
        }

        const auto timestamp_ns = std::stoll(fields[0]);
        const std::string& venue = fields[1];
        const std::string& event_type = fields[2];
        const std::string& order_id = fields[3];
        const std::string& side_field = fields[4];
        const std::string& price_field = fields[5];
        const std::string& quantity_field = fields[6];
        const std::string order_type = fields.size() > 7 ? fields[7] : "LIMIT";

        OrderEvent event;
        event.ingest_timestamp = std::chrono::nanoseconds(timestamp_ns);
        event.order.order_id = order_id;
        event.order.venue = venue;
        event.order.timestamp = event.ingest_timestamp;

        if (!side_field.empty()) {
            if (side_field == "B") {
                event.order.side = Side::Buy;
            } else if (side_field == "S") {
                event.order.side = Side::Sell;
            }
        }

        if (!price_field.empty()) {
            event.order.price = std::stod(price_field);
        }
        if (!quantity_field.empty()) {
            event.order.quantity = std::stoll(quantity_field);
        }

        if (order_type == "MARKET") {
            event.order.kind = OrderKind::Market;
        } else {
            event.order.kind = OrderKind::Limit;
        }

        if (event_type == "ADD") {
            event.type = EventType::AddOrder;
        } else if (event_type == "CANCEL") {
            event.type = EventType::CancelOrder;
            event.cancel_order_id = order_id;
        } else if (event_type == "MARKET") {
            event.type = EventType::MarketOrder;
        } else {
            continue;
        }

        events.push_back(event);
    }

    std::sort(events.begin(), events.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.ingest_timestamp < rhs.ingest_timestamp;
    });

    return events;
}

} // namespace lob
