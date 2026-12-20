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

**Linux / macOS:**
```bash
g++ -std=c++20 -O2 -Wall -Wextra src/main.cpp -o sim
./sim results/summary.csv traces/int_1 traces/fp_1 traces/mm_1
```

**Windows (PowerShell):**
```powershell
g++ -std=c++20 -O2 -Wall -Wextra src/main.cpp -o sim.exe
.\sim.exe results/summary.csv traces/int_1 traces/fp_1 traces/mm_1
```

### 2. Generate Visualization Charts

Install the Python dependencies (`pandas`, `matplotlib`, `numpy`) if needed, then run from the repository root:

```bash
python scripts/plot_results.py
```

This reads `results/summary.csv` and writes the three comparison charts to `results/charts/`.

## Metrics Evaluated

- **Predictors:** Static Always-Taken, Static Always-Not-Taken, 1-Bit Dynamic, and 2-Bit Saturating Counter (initialized to Weakly Not-Taken, state `1`).
- **BHT Sizes:** 64, 256, 1024, and 4096 entries (indexed via `pc & (size - 1)`).
- **Reported Metrics:** Total branches, misprediction count, prediction accuracy (`%`), misprediction rate (`%`), and estimated lost pipeline cycles for a classic 5-stage pipeline (**3-cycle** penalty) and a modern deep pipeline (**15-cycle** penalty).
