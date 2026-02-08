import pandas as pd
import matplotlib.pyplot as plt

FILE = "results2.txt"

df = pd.read_csv(FILE, sep=r"\s+", header=None, names=["stream", "Ft0", "Nt"])
streams = sorted(df["stream"].unique())

df = df.sort_values(["stream"]).copy()
df["t"] = df.groupby("stream").cumcount() + 1

plt.rcParams.update({
    "figure.figsize": (12, 7),
    "font.size": 14,
    "axes.titlesize": 18,
    "axes.labelsize": 14,
    "legend.fontsize": 13,
    "lines.linewidth": 2.5,
})

# 10 окон: Ft0 vs Nt для каждого потока
for s in streams[:8]:
    sub = df[df["stream"] == s].reset_index(drop=True)

    # X: шаг (момент времени t)
    x = sub["t"]

    plt.figure()
    plt.plot(x, sub["Ft0"], label="Ft0 (true)")
    plt.plot(x, sub["Nt"], label="Nt (HLL estimate)")
    plt.title(f"Stream {s}: Ft0 vs Nt")
    plt.xlabel("Step (time t)")
    plt.ylabel("Unique elements count")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()

# 11-е окно: E(Nt) и область неопределенности E(Nt) ± σ(Nt)
stats = df.groupby("t")["Nt"].agg(mean="mean", std="std").reset_index()

plt.figure()
plt.plot(stats["t"], stats["mean"], label="E(Nt)")
plt.fill_between(
    stats["t"],
    stats["mean"] - stats["std"],
    stats["mean"] + stats["std"],
    alpha=0.25,
    label="E(Nt) ± σ(Nt)"
)
plt.title("Estimate statistics: E(Nt) and uncertainty band")
plt.xlabel("Step (time t)")
plt.ylabel("Nt")
plt.grid(True, alpha=0.3)
plt.legend()
plt.tight_layout()

plt.show()
