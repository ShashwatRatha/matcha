# gen_scenarios.py
"""
Usage: uv run genScenarios.py
Generates 4 benchmark scenario CSVs by calling genCSV.py's generateCSV
with different weight/spread configs. Run this, then convert each CSV to
.bin with your converter before benchmarking.
"""
import random
from genCSV import generateCSV

SCENARIOS = {
    "cancel_heavy": dict(weights=[0.16, 0.02, 0.58, 0.14, 0.10], slots=20),
    "cancel_light": dict(weights=[0.35, 0.05, 0.30, 0.20, 0.10], slots=20),
    "tight_book":   dict(weights=[0.16, 0.02, 0.58, 0.14, 0.10], slots=15),
    "wide_book":    dict(weights=[0.16, 0.02, 0.58, 0.14, 0.10], slots=75),
}

BASE_PRICE = 1_000_000
MSG_COUNT = 1_000_000
SEED = 67

def main():
    for name, cfg in SCENARIOS.items():
        random.seed(SEED)
        print(f"Generating {name}...")
        w, s = cfg["weights"], cfg["slots"]
        generateCSV(
            basePrice=BASE_PRICE,
            slots=s,
            filename=f"data/csv/{name}.csv",
            msgNum=MSG_COUNT,
            w=w
        )
    print("Done. Convert each data/*.csv to .bin before benchmarking.")

if __name__ == "__main__":
    main()
