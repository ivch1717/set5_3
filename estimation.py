import pandas as pd
import numpy as np

FILE = "results2.txt"
B = 12
m = 2 ** B

b104 = 1.04 / np.sqrt(m)
b132 = 1.32 / np.sqrt(m)

df = pd.read_csv(FILE, sep=r"\s+", header=None, names=["stream", "Ft0", "Nt"])

# относительная ошибка и модуль
df["rel_err"] = (df["Nt"] - df["Ft0"]) / df["Ft0"]
df["abs_err"] = df["rel_err"].abs()

abs_err = df["abs_err"]

# дисперсия и стандартное отклонение относительной ошибки
var_err = df["rel_err"].var()
std_err = df["rel_err"].std()

print("Проверка точности HyperLogLog")
print(f"B = {B}, число регистров m = 2^B = {m}")
print(f"Теория: 1.04/sqrt(m) = {b104*100:.3f}%")
print(f"Теория: 1.32/sqrt(m) = {b132*100:.3f}%\n")

print(f"Средняя |ошибка|: {abs_err.mean()*100:.3f}%")
print(f"Максимальная |ошибка|: {abs_err.max()*100:.3f}%")
print(f"Дисперсия относительной ошибки: {var_err:.6e}")
print(f"Std относительной ошибки: {std_err*100:.3f}%\n")

print("Доля измерений, уложившихся в теоретические пределы:")
print(f"  |err| <= 1.04/sqrt(m): {(abs_err <= b104).mean()*100:.1f}%")
print(f"  |err| <= 1.32/sqrt(m): {(abs_err <= b132).mean()*100:.1f}%")

# последние шаги (отбрасываем первые два в каждом потоке)
last = df[df.groupby("stream").cumcount() >= 2]

print("\nДля последних шагов:")
print(f"  доля |err| <= 1.32/sqrt(m): {(last['abs_err'] <= b132).mean()*100:.1f}%")
