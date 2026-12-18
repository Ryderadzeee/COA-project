# Branch Prediction Simulator (C++20)

A trace-driven branch prediction simulator comparing **Static** (Always-Taken, Always-Not-Taken), **1-Bit**, and **2-Bit Saturating Counter** predictors across real program execution traces.

## Project Structure

- `src/predictors.hpp` — Predictor interface and Static, 1-Bit, and 2-Bit implementations
- `src/main.cpp` — High-speed trace parser, simulation driver, and CSV exporter
- `scripts/plot_results.py` — Generates comparison charts from simulation metrics
- `results/summary.csv` — Aggregated accuracy and cycle-penalty metrics
- `results/charts/` — Exported Matplotlib visualizations

## Dataset (Branch Traces)

Real-world branch traces are sourced from the UCSD CSE 240A benchmark suite (`int_1`, `fp_1`, `mm_1`, covering integer, floating-point, and multimedia workloads). Because uncompressed traces are large, they are excluded via `.gitignore`.

To reproduce the run locally:
1. Download the `.bz2` traces from the CSE 240A benchmark repository.
2. Extract them directly into a `traces/` folder at the project root (`traces/int_1`, `traces/fp_1`, `traces/mm_1`).

## Build & Run

### 1. Compile and Run the C++20 Simulator
```bash
g++ -std=c++20 -O2 -Wall -Wextra src/main.cpp -o sim
./sim results/summary.csv traces/int_1 traces/fp_1 traces/mm_1