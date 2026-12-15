import csv
import matplotlib.pyplot as plt

def read(name):
    with open(name, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))

def col(rows, key):
    return [float(r[key]) for r in rows]

fuel = read("traj_minFuel.csv")
time = read("traj_minTime.csv")
env = read("envelope.csv")
runs = ((fuel, "Минимум топлива", "#d62728"), (time, "Минимум времени", "#1f77b4"))

fig, ax = plt.subplots(2, 2, figsize=(14, 9))
fig.suptitle("Ил-76, вариант 4: оптимальная траектория (динамическое программирование)")

H = col(env, "H_m")
ax[0][0].plot(col(env, "Vmin_kmh"), H, color="gray", label="Граница области полёта")
ax[0][0].plot(col(env, "Vmax_kmh"), H, color="gray")
panels = ((ax[0][0], "V_kmh", "H_m", "V, км/ч", "H, м", "Траектория в плоскости V-H"),
          (ax[0][1], "L_km", "alpha_deg", "L, км", "alpha, град", "Угол атаки по дальности"),
          (ax[1][0], "L_km", "H_m", "L, км", "H, м", "Высота полёта по дальности"),
          (ax[1][1], "L_km", "fuel_kg", "L, км", "Gт, кг", "Расход топлива по дальности"))
for a, x, y, xl, yl, t in panels:
    for rows, label, color in runs:
        a.plot(col(rows, x), col(rows, y), "o-", ms=3, color=color, label=label)
    a.set_xlabel(xl)
    a.set_ylabel(yl)
    a.set_title(t)
    a.grid(True, alpha=0.4)
    a.legend()
ax[0][0].set_xlim(250, 850)
ax[0][0].set_ylim(0, 6500)
fig.tight_layout()
fig.savefig("il76_results.png", dpi=150)
plt.show()
