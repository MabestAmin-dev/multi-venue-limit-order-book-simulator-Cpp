#pragma once

#include "event.hpp"
#include "metrics.hpp"
#include "spsc_queue.hpp"

#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace lob {

struct SimulationResult {
    std::map<std::string, MetricsReport> venue_reports;
};

class Simulation {
public:
    explicit Simulation(std::vector<OrderEvent> events, std::size_t queue_capacity = 1 << 16);
    SimulationResult run();

private:
    struct VenueEngine {
        std::string venue;
        SpscQueue<OrderEvent> queue;
        Metrics metrics;
        std::thread worker;

        explicit VenueEngine(std::string v, std::size_t capacity);
        VenueEngine(VenueEngine&&) noexcept = default;
        VenueEngine& operator=(VenueEngine&&) noexcept = default;

        VenueEngine(const VenueEngine&) = delete;
        VenueEngine& operator=(const VenueEngine&) = delete;
    };

    void start_workers();
    void dispatch_events();
    void stop_workers();

    std::vector<OrderEvent> events_;
    std::size_t queue_capacity_;
    std::map<std::string, std::unique_ptr<VenueEngine>> engines_;
};

} // namespace lob
