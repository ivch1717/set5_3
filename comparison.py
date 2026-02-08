import pandas as pd
import numpy as np

FILE1 = "results.txt"    # старая версия
FILE2 = "results2.txt"   # новая версия
B = 12
m = 2 ** B

b104 = 1.04 / np.sqrt(m)
b132 = 1.32 / np.sqrt(m)

def load_and_prepare(path: str) -> pd.DataFrame:
    df = pd.read_csv(path, sep=r"\s+", header=None, names=["stream", "Ft0", "Nt"])
    df["t"] = df.groupby("stream").cumcount() + 1
    df["rel_err"] = (df["Nt"] - df["Ft0"]) / df["Ft0"]
    df["abs_err"] = df["rel_err"].abs()
    return df

def summarize_small(df: pd.DataFrame, name: str, small_steps: int) -> dict:
    small = df[df["t"] <= small_steps]
    return {
        "name": name,
        "n_points": len(small),
        "mean_abs_err": small["abs_err"].mean(),
        "max_abs_err": small["abs_err"].max(),
        "std_rel_err": small["rel_err"].std(),
        "var_rel_err": small["rel_err"].var(),
        "share_104": (small["abs_err"] <= b104).mean(),
        "share_132": (small["abs_err"] <= b132).mean(),
        "mean_Ft0": small["Ft0"].mean(),
    }

df1 = load_and_prepare(FILE1)
df2 = load_and_prepare(FILE2)

max_t = int(min(df1["t"].max(), df2["t"].max()))
small_steps = min(4, max_t)

s1 = summarize_small(df1, "results.txt (старая)", small_steps)
s2 = summarize_small(df2, "results2.txt (новая)", small_steps)

print("Сравнение на малых данных (первые шаги потока)")
print(f"B = {B}, m = {m}")
print(f"Теория: 1.04/sqrt(m) = {b104*100:.3f}%, 1.32/sqrt(m) = {b132*100:.3f}%")
print(f"Считаем малыми первые {small_steps} шага(ов). Среднее Ft0 на этих шагах: ~{s1['mean_Ft0']:.0f}\n")

def pr(s: dict):
    print(s["name"])
    print(f"  точек: {s['n_points']}")
    print(f"  средняя |ошибка|: {s['mean_abs_err']*100:.3f}%")
    print(f"  максимальная |ошибка|: {s['max_abs_err']*100:.3f}%")
    print(f"  std(rel_err): {s['std_rel_err']*100:.3f}%")
    print(f"  доля |err| <= 1.04/sqrt(m): {s['share_104']*100:.1f}%")
    print(f"  доля |err| <= 1.32/sqrt(m): {s['share_132']*100:.1f}%\n")

pr(s1)
pr(s2)

print("Разница (новая - старая) на малых шагах:")
print(f"  Δ средняя |ошибка|: {(s2['mean_abs_err'] - s1['mean_abs_err'])*100:+.3f}%")
print(f"  Δ максимальная |ошибка|: {(s2['max_abs_err'] - s1['max_abs_err'])*100:+.3f}%")
print(f"  Δ std(rel_err): {(s2['std_rel_err'] - s1['std_rel_err'])*100:+.3f}%")
print(f"  Δ доля <= 1.04/sqrt(m): {(s2['share_104'] - s1['share_104'])*100:+.1f}%")
print(f"  Δ доля <= 1.32/sqrt(m): {(s2['share_132'] - s1['share_132'])*100:+.1f}%")
