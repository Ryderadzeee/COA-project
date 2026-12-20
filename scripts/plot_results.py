from pathlib import Path
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

CSV_PATH = Path("results/summary.csv")
OUT_DIR = Path("results/charts")
OUT_DIR.mkdir(parents=True, exist_ok=True)

df = pd.read_csv(CSV_PATH)
traces = list(df["trace"].unique())
max_bht = int(df.loc[df["table_size"] > 0, "table_size"].max())

plt.rcParams.update({
    "font.size": 10,
    "axes.titlesize": 12,
    "axes.titleweight": "bold",
    "axes.grid": True,
    "grid.alpha": 0.3,
    "axes.axisbelow": True,
})

COLORS = {
    "Static-Taken": "#94a3b8",
    "Static-NotTaken": "#cbd5e1",
    "1-Bit": "#3b82f6",
    "2-Bit": "#10b981",
}


def get_comparison_subset() -> pd.DataFrame:
    return df[(df["table_size"] == 0) | (df["table_size"] == max_bht)].copy()

def plot_accuracy_comparison() -> None:
    sub = get_comparison_subset()
    predictors = ["Static-Taken", "Static-NotTaken", "1-Bit", "2-Bit"]
    labels = [
        "Static-Taken",
        "Static-NotTaken",
        f"1-Bit ({max_bht})",
        f"2-Bit ({max_bht})",
    ]

    x = np.arange(len(traces))
    width = 0.2

    fig, ax = plt.subplots(figsize=(max(8, len(traces) * 2.6), 5))
    for i, (pred, lbl) in enumerate(zip(predictors, labels)):
        vals = [
            sub[(sub["trace"] == t) & (sub["predictor"] == pred)]["accuracy_pct"].values[0]
            for t in traces
        ]
        bars = ax.bar(x + (i - 1.5) * width, vals, width, label=lbl, color=COLORS[pred], edgecolor="black", linewidth=0.5)
        for bar, val in zip(bars, vals):
            ax.text(
                bar.get_x() + bar.get_width() / 2,
                val + 1.0,
                f"{val:.1f}%",
                ha="center",
                va="bottom",
                fontsize=8,
            )

    ax.set_xticks(x)
    ax.set_xticklabels(traces)
    ax.set_ylim(0, 108)
    ax.set_ylabel("Prediction Accuracy (%)")
    ax.set_title("Branch Prediction Accuracy Across Workloads")
    ax.legend(frameon=True)
    fig.tight_layout()
    fig.savefig(OUT_DIR / "01_accuracy_comparison.png", dpi=300)
    plt.close(fig)

def plot_bht_scaling() -> None:
    dyn = df[df["table_size"] > 0].copy()
    sizes = sorted(dyn["table_size"].unique())
    size_labels = [str(int(s)) for s in sizes]
    x = np.arange(len(sizes))

    ncols = min(3, len(traces))
    nrows = int(np.ceil(len(traces) / ncols))
    fig, axes = plt.subplots(nrows, ncols, figsize=(4.5 * ncols, 4 * nrows), squeeze=False)

    for idx, trace in enumerate(traces):
        ax = axes[idx // ncols][idx % ncols]
        tdf = dyn[dyn["trace"] == trace]

        for pred, marker in [("1-Bit", "o"), ("2-Bit", "s")]:
            pdf = tdf[tdf["predictor"] == pred].sort_values("table_size")
            ax.plot(
                x,
                pdf["accuracy_pct"],
                marker=marker,
                linewidth=2,
                markersize=6,
                label=pred,
                color=COLORS[pred],
            )
            for xi, yi in zip(x, pdf["accuracy_pct"]):
                ax.annotate(
                    f"{yi:.1f}%",
                    (xi, yi),
                    textcoords="offset points",
                    xytext=(0, 6 if pred == "2-Bit" else -13),
                    ha="center",
                    fontsize=8,
                )

        ax.set_title(f"Trace: {trace}")
        ax.set_xticks(x)
        ax.set_xticklabels(size_labels)
        ax.set_xlabel("BHT Entries")
        ax.set_ylabel("Accuracy (%)")
        ymin = max(0, tdf["accuracy_pct"].min() - 4)
        ymax = min(101, tdf["accuracy_pct"].max() + 3)
        ax.set_ylim(ymin, ymax)
        ax.legend(loc="lower right", frameon=True)

    for idx in range(len(traces), nrows * ncols):
        axes[idx // ncols][idx % ncols].axis("off")

    fig.suptitle("Effect of Branch History Table (BHT) Size on Accuracy", fontsize=13, fontweight="bold")
    fig.tight_layout()
    fig.savefig(OUT_DIR / "02_bht_scaling.png", dpi=300)
    plt.close(fig)


def plot_cycle_penalties() -> None:
    sub = get_comparison_subset()
    predictors = ["Static-Taken", "Static-NotTaken", "1-Bit", "2-Bit"]
    labels = [
        "Static-Taken",
        "Static-NotTaken",
        f"1-Bit ({max_bht})",
        f"2-Bit ({max_bht})",
    ]

    x = np.arange(len(traces))
    width = 0.2

    fig, axes = plt.subplots(1, 2, figsize=(max(11, len(traces) * 3.8), 5))
    configs = [
        ("penalty_3cyc", "Classic 5-Stage Pipeline (3-Cycle Penalty)"),
        ("penalty_15cyc", "Modern Deep Pipeline (15-Cycle Penalty)"),
    ]

    for ax, (col, title) in zip(axes, configs):
        for i, (pred, lbl) in enumerate(zip(predictors, labels)):
            vals = [
                sub[(sub["trace"] == t) & (sub["predictor"] == pred)][col].values[0] / 1e6
                for t in traces
            ]
            bars = ax.bar(
                x + (i - 1.5) * width,
                vals,
                width,
                label=lbl,
                color=COLORS[pred],
                edgecolor="black",
                linewidth=0.5,
            )
            for bar, val in zip(bars, vals):
                ax.text(
                    bar.get_x() + bar.get_width() / 2,
                    val + max(vals) * 0.015,
                    f"{val:.2f}M",
                    ha="center",
                    va="bottom",
                    fontsize=7.5,
                    rotation=45,
                )

        ax.set_xticks(x)
        ax.set_xticklabels(traces)
        ax.set_ylabel("Lost Cycles (Millions)")
        ax.set_title(title)
        ax.margins(y=0.18)
        ax.legend(frameon=True, fontsize=8)

    fig.suptitle("Pipeline Cycles Lost to Branch Mispredictions", fontsize=13, fontweight="bold")
    fig.tight_layout()
    fig.savefig(OUT_DIR / "03_cycle_penalties.png", dpi=300)
    plt.close(fig)


if __name__ == "__main__":
    plot_accuracy_comparison()
    plot_bht_scaling()
    plot_cycle_penalties()
    print(f"Saved 3 charts to {OUT_DIR.resolve()}")