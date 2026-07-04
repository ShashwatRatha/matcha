# /// script
# dependencies = [
#   "pandas",
#   "matplotlib",
# ]
# ///

"""
Usage: uv run analyse.py <results.csv> [output-dir]
Reads a benchmark results CSV (columns: msg_type,latency_ns) and produces
per-type + cumulative percentile summaries and histogram plots.
"""
import sys
from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt

TYPE_NAMES = {
    'A': 'Add', 'F': 'Add(MPID)', 'X': 'Cancel',
    'D': 'Delete', 'U': 'Replace', 'S': 'System', 'N': 'Null',
}

def load(path: str) -> pd.DataFrame:
    df = pd.read_csv(path, names=["msg_type", "latency_ns"], header=None)
    # your CSV has no header row based on how you're writing it — adjust if you add one
    return df

def summarize(df: pd.DataFrame) -> pd.DataFrame:
    percentiles = [.5, .9, .99, .999]
    per_type = df.groupby("msg_type")["latency_ns"].describe(percentiles=percentiles)
    cumulative = df["latency_ns"].describe(percentiles=percentiles)
    cumulative.name = "ALL"
    summary = pd.concat([per_type, cumulative.to_frame().T])
    return summary

def plot_histograms(df: pd.DataFrame, out_dir: Path):
    fig, ax = plt.subplots(figsize=(10, 6))
    for msg_type, group in df.groupby("msg_type"):
        label = TYPE_NAMES.get(msg_type, msg_type)
        ax.hist(group["latency_ns"], bins=100, alpha=0.5, label=f"{label} (n={len(group)})")
    ax.set_xlabel("Latency (ns)")
    ax.set_ylabel("Count")
    ax.set_yscale("log")
    ax.set_title("Latency distribution by message type")
    ax.legend()
    fig.savefig(out_dir / "latency_histogram.png", dpi=150)
    plt.close(fig)

    # cumulative-only view, often clearer on its own
    fig, ax = plt.subplots(figsize=(10, 6))
    ax.hist(df["latency_ns"], bins=150, color="steelblue")
    ax.set_xlabel("Latency (ns)")
    ax.set_ylabel("Count")
    ax.set_yscale("log")
    ax.set_title("Cumulative latency distribution")
    fig.savefig(out_dir / "latency_cumulative.png", dpi=150)
    plt.close(fig)

def plot_percentile_bar(summary: pd.DataFrame, out_dir: Path):
    cols = ["50%", "90%", "99%", "99.9%"]
    available = [c for c in cols if c in summary.columns]
    ax = summary[available].plot(kind="bar", figsize=(10, 6))
    ax.set_ylabel("Latency (ns)")
    ax.set_title("Percentile latency by message type")
    ax.figure.tight_layout()
    ax.figure.savefig(out_dir / "percentile_bar.png", dpi=150)
    plt.close(ax.figure)

def main():
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <results.csv> [output-dir]")
        sys.exit(1)

    csv_path = sys.argv[1]
    out_dir = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(".")
    out_dir.mkdir(parents=True, exist_ok=True)

    df = load(csv_path)
    summary = summarize(df)

    print(summary.to_string())
    summary.to_csv(out_dir / "summary.csv")# quick check in analyze.py or a scratch script
    outliers = df[(df["msg_type"] == "A") & (df["latency_ns"] > 100_000)]
    print(len(outliers), "outlier Adds out of", len(df[df["msg_type"]=="A"]))
    print(outliers["latency_ns"].describe())

    plot_histograms(df, out_dir)
    plot_percentile_bar(summary, out_dir)
    print(f"\nPlots written to {out_dir}/")

if __name__ == "__main__":
    main()
