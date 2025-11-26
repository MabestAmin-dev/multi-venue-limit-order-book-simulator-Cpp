# Limit Order Book Simulation

LimitOrderBookSim is a modern C++20 project that emulates a multi-venue equity limit order book. It was designed as a systems-oriented portfolio piece for quantitative developer roles, showcasing low-latency event handling, lock-free queues, book matching logic, and performance-friendly data structures.

## Highlights

- **Event-driven architecture** that replays historical or synthetic feeds per venue.
- **Lock-free SPSC ring buffers** for ingestion-to-matching hand-off without mutex contention.
- **Price-time priority matching engine** with deterministic fills and maker/taker attribution.
- **Per-venue analytics** capturing trade statistics, spreads, and depth snapshots.
- **Modular build** with CMake, unit tests, and a reproducible sample dataset.

## Build & Test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

## Running the Simulator

```bash
./build/lob_sim data/sample_events.csv
```

Use `--queue-capacity <N>` to tune the lock-free queue size (power of two).

## Project Layout

- `include/` — Public headers for the order model, matching engine, metrics, and simulator.
- `src/` — Implementation files including the event stream parser and CLI driver.
- `tests/` — Lightweight unit tests validating the matching semantics.
- `data/` — Sample CSV event stream demonstrating two venues (ARCA, BATS).

## Extending the Platform

- Integrate decoded ITCH/LOBSTER data ingest by extending `EventStream`.
- Add jitter/latency instrumentation around the queue hand-off.
- Plug in a concurrency profiler (Intel VTune, Tracy) to capture hotspots.
- Export metrics as Arrow/Parquet for downstream research notebooks.
- Replace the SPSC queue with a multi-producer variant for research/order gateway fusion.

The codebase you see here is a solid foundation for a production-grade matching engine prototype and provides strong demonstration material for quant developer interviews.
