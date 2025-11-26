#include "event_stream.hpp"
#include "simulation.hpp"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

void print_usage() {
    std::cout << "Usage: lob_sim <events_csv> [--queue-capacity N]" << std::endl;
}

} // namespace

int main(int argc, char** argv) {
    using namespace lob;

    if (argc < 2) {
        print_usage();
        return 1;
    }

    std::string events_path = argv[1];
    std::size_t queue_capacity = 1 << 16;

    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--queue-capacity" && i + 1 < argc) {
            queue_capacity = static_cast<std::size_t>(std::stoul(argv[++i]));
        }
    }

    try {
        auto events = EventStream::from_csv(events_path);
        Simulation simulation(std::move(events), queue_capacity);
        const auto result = simulation.run();

        std::cout << std::fixed << std::setprecision(4);
        for (const auto& [venue, report] : result.venue_reports) {
            std::cout << "\n=== Venue: " << venue << " ===" << std::endl;
            std::cout << "Trades: " << report.trade_count << "\n";
            std::cout << "Executed Qty: " << report.total_traded_quantity << "\n";
            std::cout << "Notional: " << report.total_notional << "\n";
            std::cout << "Average Fill Price: " << report.average_fill_price << "\n";
            std::cout << "Average Spread: " << report.average_spread << "\n";
            std::cout << "Max Spread: " << report.max_spread << "\n";
            if (!report.snapshots.empty()) {
                std::cout << "Snapshots: " << report.snapshots.size() << std::endl;
            }
        }
    } catch (const std::exception& ex) {
        std::cerr << "Simulation failed: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
