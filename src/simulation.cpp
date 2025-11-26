#include "simulation.hpp"

#include "event.hpp"
#include "limit_order_book.hpp"
#include "order.hpp"

#include <chrono>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>

namespace lob {

Simulation::VenueEngine::VenueEngine(std::string v, std::size_t capacity)
    : venue(std::move(v)), queue(capacity), metrics(venue) {}

Simulation::Simulation(std::vector<OrderEvent> events, std::size_t queue_capacity)
    : events_(std::move(events)), queue_capacity_(queue_capacity) {}

SimulationResult Simulation::run() {
    if (events_.empty()) {
        return SimulationResult{};
    }

    std::set<std::string> venues;
    for (const auto& event : events_) {
        if (!event.order.venue.empty()) {
            venues.insert(event.order.venue);
        }
    }

    if (venues.empty()) {
        throw std::runtime_error("No venues detected in event stream");
    }

    for (const auto& venue : venues) {
        engines_.emplace(venue, std::make_unique<VenueEngine>(venue, queue_capacity_));
    }

    start_workers();
    dispatch_events();
    stop_workers();

    SimulationResult result;
    for (auto& [venue, engine] : engines_) {
        result.venue_reports.emplace(venue, engine->metrics.finalize());
    }

    return result;
}

void Simulation::start_workers() {
    for (auto& [venue, engine] : engines_) {
        auto* engine_ptr = engine.get();
        engine_ptr->worker = std::thread([engine_ptr]() {
            LimitOrderBook book(engine_ptr->venue);
            OrderEvent event;
            std::chrono::nanoseconds last_timestamp{0};

            for (;;) {
                while (!engine_ptr->queue.pop(event)) {
                    std::this_thread::yield();
                }

                if (event.type == EventType::EndOfStream) {
                    break;
                }

                last_timestamp = event.ingest_timestamp;

                switch (event.type) {
                case EventType::AddOrder: {
                    if (event.order.kind == OrderKind::Limit) {
                        const auto reports = book.add_limit_order(event.order);
                        for (const auto& report : reports) {
                            engine_ptr->metrics.record_trade(report);
                        }
                    } else if (event.order.kind == OrderKind::Market) {
                        const auto reports = book.execute_market_order(event.order.order_id, event.order.side, event.order.quantity, event.ingest_timestamp);
                        for (const auto& report : reports) {
                            engine_ptr->metrics.record_trade(report);
                        }
                    }
                    break;
                }
                case EventType::MarketOrder: {
                    const auto reports = book.execute_market_order(event.order.order_id, event.order.side, event.order.quantity, event.ingest_timestamp);
                    for (const auto& report : reports) {
                        engine_ptr->metrics.record_trade(report);
                    }
                    break;
                }
                case EventType::CancelOrder: {
                    const auto report = book.cancel_order(event.cancel_order_id.value_or(event.order.order_id), event.ingest_timestamp);
                    if (report) {
                        engine_ptr->metrics.record_trade(*report);
                    }
                    break;
                }
                case EventType::EndOfStream:
                    break;
                }

                engine_ptr->metrics.record_book_state(book, event.ingest_timestamp);
            }

            if (last_timestamp != std::chrono::nanoseconds{0}) {
                engine_ptr->metrics.record_book_state(book, last_timestamp + std::chrono::nanoseconds{1});
            }
        });
    }
}

void Simulation::dispatch_events() {
    for (const auto& event : events_) {
        auto it = engines_.find(event.order.venue);
        if (it == engines_.end()) {
            continue;
        }

        OrderEvent copy = event;
        while (!it->second->queue.push(copy)) {
            std::this_thread::yield();
        }
    }

    OrderEvent shutdown;
    shutdown.type = EventType::EndOfStream;
    shutdown.ingest_timestamp = std::chrono::nanoseconds{0};

    for (auto& [venue, engine] : engines_) {
        while (!engine->queue.push(shutdown)) {
            std::this_thread::yield();
        }
    }
}

void Simulation::stop_workers() {
    for (auto& [venue, engine] : engines_) {
        if (engine->worker.joinable()) {
            engine->worker.join();
        }
    }
}

} // namespace lob
