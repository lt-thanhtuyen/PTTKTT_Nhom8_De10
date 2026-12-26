#!/usr/bin/env python3
"""plot.py — Tổng hợp số liệu thô (results/raw.csv) và vẽ mọi đồ thị độ phức tạp.

Dùng:  .venv/bin/python scripts/plot.py results/raw.csv
Sinh ra:
  results/summary.csv     trung bình, độ lệch chuẩn theo (nhóm, loại, n, giải thuật)
  results/fit_table.csv   tỉ số đo được / lý thuyết theo từng n (kiểm tra hằng số ẩn)
  results/thresholds.csv  ngưỡng mật độ Floyd–Warshall vs n lần Dijkstra
  figures/*.png           đồ thị (mỗi giải thuật 1 hình + hình so sánh)

Đường lý thuyết: c·f(n, m) với hằng số c ước lượng = trung bình NHÂN của y/f trên
nửa trên các kích thước (vùng tiệm cận, ít bị chi phí cố định chi phối).
"""
import csv
import math
import statistics as stats
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
RAW = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "results" / "raw.csv"
FIG = ROOT / "figures"
RES = ROOT / "results"
FIG.mkdir(exist_ok=True)

lg = lambda x: math.log2(max(x, 2))
# Hàm lý thuyết f(n, m) của từng giải thuật
THEORY = {
    "dijkstra_array": ("n² + m", lambda n, m: n * n + m),
    "dijkstra_heap": ("(n + m)·log₂n", lambda n, m: (n + m) * lg(n)),
    "bellman_ford": ("n·m", lambda n, m: n * m),
    "floyd_warshall": ("n³", lambda n, m: n ** 3),
    "n_dijkstra_array": ("n³ + n·m", lambda n, m: n ** 3 + n * m),
    "n_dijkstra_heap": ("n(n + m)·log₂n", lambda n, m: n * (n + m) * lg(n)),
}
NAMES = {
    "dijkstra_array": "Dijkstra mảng", "dijkstra_heap": "Dijkstra heap",
    "bellman_ford": "Bellman–Ford", "floyd_warshall": "Floyd–Warshall",
    "n_dijkstra_array": "n × Dijkstra mảng", "n_dijkstra_heap": "n × Dijkstra heap",
}
GROUPS = {
    "sparse_large": "thưa m=5n", "sparse_small": "thưa m=5n", "dense": "dày p=0,5",
    "chain": "chuỗi", "dij_worst": "DAG xấu nhất", "density": "quét mật độ",
}
COLORS = {
    "dijkstra_array": "#1f77b4", "dijkstra_heap": "#d62728", "bellman_ford": "#2ca02c",
    "floyd_warshall": "#9467bd", "n_dijkstra_array": "#1f77b4", "n_dijkstra_heap": "#d62728",
}

# ------------------------------------------------------------------ đọc và tổng hợp
rows = list(csv.DictReader(open(RAW, encoding="utf-8")))
if not rows:
    sys.exit("raw.csv rong")
agg = defaultdict(lambda: {"t": [], "ops": [], "m": [], "passes": [], "upd": []})
for r in rows:
    key = (r["group"], r["type"], int(r["n"]), float(r["p"]), r["algorithm"])
    a = agg[key]
    a["t"].append(float(r["time_ms"]))
    if r["rep"] == "1":  # số phép toán tất định: lấy 1 lần cho mỗi bộ dữ liệu
        a["ops"].append(int(r["ops"]))
        a["m"].append(int(r["m"]))
        a["passes"].append(int(r["passes"]))
        a["upd"].append(int(r["updates"]))

summary = []
for (g, t, n, p, alg), a in sorted(agg.items()):
    summary.append(dict(group=g, type=t, n=n, p=p, algorithm=alg,
                        m=stats.mean(a["m"]), runs=len(a["t"]), sets=len(a["ops"]),
                        time_ms=stats.mean(a["t"]),
                        time_std=stats.stdev(a["t"]) if len(a["t"]) > 1 else 0.0,
                        ops=stats.mean(a["ops"]),
                        ops_std=stats.stdev(a["ops"]) if len(a["ops"]) > 1 else 0.0,
                        passes=stats.mean(a["passes"]), updates=stats.mean(a["upd"])))
with open(RES / "summary.csv", "w", newline="", encoding="utf-8") as f:
    w = csv.DictWriter(f, fieldnames=list(summary[0].keys()))
    w.writeheader()
    for s in summary:
        w.writerow({k: (f"{v:.6g}" if isinstance(v, float) else v) for k, v in s.items()})


def series(group, alg, typ=None, p=None):
    out = [s for s in summary if s["group"] == group and s["algorithm"] == alg
           and (typ is None or s["type"] == typ) and (p is None or abs(s["p"] - p) < 1e-9)]
    return sorted(out, key=lambda s: s["n"])


def fit_const(ys, fs):
    """Hằng số c sao cho y ≈ c·f, ước lượng trên nửa trên các kích thước."""
    pts = [(y, f) for y, f in zip(ys, fs) if y > 0 and f > 0]
    half = pts[len(pts) // 2:] or pts
    return math.exp(stats.mean(math.log(y / f) for y, f in half))


fit_rows = []


def draw(ax, ser, alg, metric, label, color, theory=None, marker="o", ls="--"):
    """Vẽ điểm thực nghiệm (có thanh sai số) + đường lý thuyết c·f đã khớp hằng số."""
    if not ser:
        return
    xs = [s["n"] for s in ser]
    ys = [s[metric] for s in ser]
    err = [s["time_std"] if metric == "time_ms" else s["ops_std"] for s in ser]
    ax.errorbar(xs, ys, yerr=err, fmt=marker, color=color, ms=5, capsize=3, label=f"{label} (đo)")
    tname, tf = theory or THEORY[alg]
    fs = [tf(s["n"], s["m"]) for s in ser]
    c = fit_const(ys, fs)
    ax.plot(xs, [c * f for f in fs], ls, color=color, alpha=0.75, label=f"{c:.3g}·{tname}")
    for s, y, f in zip(ser, ys, fs):
        fit_rows.append(dict(algorithm=alg, group=s["group"], type=s["type"], n=s["n"], m=round(s["m"]),
                             metric=metric, theory=tname, measured=y, ratio=y / f if f else 0))


def style(ax, title, ylabel, logy=True, logx=True):
    ax.set_title(title, fontsize=10)
    ax.set_xlabel("Kích thước đầu vào n (số đỉnh)")
    ax.set_ylabel(ylabel)
    if logx:
        ax.set_xscale("log")
    if logy:
        ax.set_yscale("log")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(fontsize=7)


def save(fig, name):
    fig.tight_layout()
    fig.savefig(FIG / name, dpi=150)
    plt.close(fig)
    print("  da ve", name)


TIME = "Thời gian (ms)"
OPS = "Số phép toán cơ bản"

# ------------------------------------------------------------------ 1 hình / giải thuật
def per_algo(alg, groups, fname, extra=None):
    fig, axs = plt.subplots(1, 2, figsize=(12, 4.6))
    markers = ["o", "s", "^", "D"]
    pal = ["#1f77b4", "#d62728", "#2ca02c", "#ff7f0e"]
    for i, (g, typ) in enumerate(groups):
        ser = series(g, alg, typ)
        lab = GROUPS[g] if typ in (None, "sparse", "dense") else typ
        draw(axs[0], ser, alg, "time_ms", lab, pal[i], marker=markers[i])
        draw(axs[1], ser, alg, "ops", lab, pal[i], marker=markers[i])
    style(axs[0], f"{NAMES[alg]} — thời gian", TIME)
    style(axs[1], f"{NAMES[alg]} — số phép toán", OPS)
    if extra:
        extra(axs)
    save(fig, fname)


per_algo("dijkstra_array", [("sparse_large", None), ("dense", None), ("dij_worst", None)], "fig_dijkstra_array.png")
per_algo("dijkstra_heap", [("sparse_large", None), ("dense", None), ("dij_worst", None)], "fig_dijkstra_heap.png")
per_algo("floyd_warshall", [("sparse_small", None), ("dense", None)], "fig_floyd_warshall.png")
per_algo("n_dijkstra_array", [("sparse_small", None), ("dense", None)], "fig_n_dijkstra_array.png")
per_algo("n_dijkstra_heap", [("sparse_small", None), ("dense", None)], "fig_n_dijkstra_heap.png")

# Bellman–Ford: tốt nhất / xấu nhất / ngẫu nhiên, mỗi loại có đường lý thuyết riêng
fig, axs = plt.subplots(1, 3, figsize=(17, 4.8))
bf_cases = [
    ("chain", "chain_worst", "chuỗi quét ngược (xấu nhất)", ("n·m", lambda n, m: n * m), "#d62728"),
    ("chain", "chain_best", "chuỗi quét xuôi (tốt nhất)", ("m", lambda n, m: m), "#2ca02c"),
    ("sparse_large", "sparse", "ngẫu nhiên thưa m=5n", ("m·log₂n", lambda n, m: m * lg(n)), "#1f77b4"),
    ("dense", "dense", "ngẫu nhiên dày p=0,5", ("m·log₂n", lambda n, m: m * lg(n)), "#ff7f0e"),
]
for g, typ, lab, th, col in bf_cases:
    ser = series(g, "bellman_ford", typ)
    draw(axs[0], ser, "bellman_ford", "time_ms", lab, col, theory=th)
    draw(axs[1], ser, "bellman_ford", "ops", lab, col, theory=th)
    axs[2].plot([s["n"] for s in ser], [s["passes"] for s in ser], "o-", color=col, label=lab)
axs[2].plot([125, 16000], [125, 16000], ":", color="gray", label="n (cận trên số lượt)")
style(axs[0], "Bellman–Ford — thời gian", TIME)
style(axs[1], "Bellman–Ford — số phép xét cạnh", OPS)
style(axs[2], "Bellman–Ford — số lượt quét thực tế", "Số lượt (kể cả lượt kiểm tra)")
save(fig, "fig_bellman_ford.png")

# ------------------------------------------------------------------ so sánh chung
def compare(groups_algs, fname, title):
    fig, axs = plt.subplots(1, len(groups_algs), figsize=(6 * len(groups_algs), 4.6))
    axs = axs if isinstance(axs, (list, tuple)) or hasattr(axs, "__len__") else [axs]
    for ax, (g, algs, sub) in zip(axs, groups_algs):
        for alg in algs:
            ser = series(g, alg)
            ax.errorbar([s["n"] for s in ser], [s["time_ms"] for s in ser],
                        yerr=[s["time_std"] for s in ser], fmt="o", ms=4, capsize=2,
                        color=COLORS[alg], label=NAMES[alg],
                        ls="--" if alg in ("n_dijkstra_array",) else "-")
        style(ax, f"{title} — {sub}", TIME)
    save(fig, fname)


compare([("sparse_large", ["dijkstra_array", "dijkstra_heap", "bellman_ford"], "đồ thị thưa m = 5n"),
         ("dense", ["dijkstra_array", "dijkstra_heap", "bellman_ford"], "đồ thị dày p = 0,5")],
        "fig_compare_sssp.png", "Một nguồn")
compare([("sparse_small", ["floyd_warshall", "n_dijkstra_array", "n_dijkstra_heap"], "đồ thị thưa m = 5n"),
         ("dense", ["floyd_warshall", "n_dijkstra_array", "n_dijkstra_heap"], "đồ thị dày p = 0,5")],
        "fig_compare_apsp.png", "Mọi cặp")

# ------------------------------------------------------------------ ngưỡng mật độ
dens_n = sorted({s["n"] for s in summary if s["group"] == "density"})
thr_rows = []
if dens_n:
    fig, axs = plt.subplots(1, len(dens_n) + 1, figsize=(5.2 * (len(dens_n) + 1), 4.6))
    for ax, n in zip(axs, dens_n):
        def pts(alg, metric="time_ms"):
            ser = sorted([s for s in summary if s["group"] == "density" and s["n"] == n and s["algorithm"] == alg],
                         key=lambda s: s["m"])
            return [s["m"] / (n * (n - 1)) for s in ser], [s[metric] for s in ser], ser
        for alg in ("floyd_warshall", "n_dijkstra_heap", "n_dijkstra_array"):
            xs, ys, ser = pts(alg)
            ax.errorbar(xs, ys, yerr=[s["time_std"] for s in ser], fmt="o", ms=4, capsize=2,
                        color=COLORS[alg], label=NAMES[alg], ls="--" if alg == "n_dijkstra_array" else "-")
        # Ngưỡng: mật độ nhỏ nhất mà n×Dijkstra heap chậm hơn Floyd (nội suy tuyến tính theo log mật độ)
        for metric in ("time_ms", "ops"):
            xf, yf, _ = pts("floyd_warshall", metric)
            xh, yh, _ = pts("n_dijkstra_heap", metric)
            diff = [b - a for a, b in zip(yf, yh)]  # > 0: Dijkstra chậm hơn
            thr = None
            for i in range(1, len(diff)):
                if diff[i - 1] < 0 <= diff[i]:
                    x0, x1 = math.log(xh[i - 1]), math.log(xh[i])
                    thr = math.exp(x0 + (x1 - x0) * (-diff[i - 1]) / (diff[i] - diff[i - 1]))
                    break
            if thr is None and diff and diff[0] >= 0:
                thr = xh[0]
            thr_rows.append(dict(n=n, metric=metric, threshold_density=thr if thr else "",
                                 threshold_avg_outdegree=thr * (n - 1) if thr else ""))
            if metric == "time_ms" and thr:
                ax.axvline(thr, color="gray", ls=":", label=f"ngưỡng ≈ {thr:.3f}")
        style(ax, f"n = {n}: thời gian theo mật độ", TIME, logy=True, logx=True)
        ax.set_xlabel("Mật độ d = m / (n(n−1))")
    # Ô cuối: ngưỡng theo n
    ax = axs[-1]
    for metric, mk, lab in (("time_ms", "o-", "theo thời gian"), ("ops", "s--", "theo số phép toán")):
        xs = [r["n"] for r in thr_rows if r["metric"] == metric and r["threshold_density"] != ""]
        ys = [r["threshold_density"] for r in thr_rows if r["metric"] == metric and r["threshold_density"] != ""]
        ax.plot(xs, ys, mk, label=lab)
    xs = list(dens_n)
    ax.plot(xs, [1 / lg(n) for n in xs], ":", color="gray", label="lý thuyết ~ 1/log₂n")
    ax.set_title("Ngưỡng mật độ: Floyd nhanh hơn n×Dijkstra heap", fontsize=10)
    ax.set_xlabel("n")
    ax.set_ylabel("Mật độ ngưỡng d*")
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=7)
    save(fig, "fig_density_threshold.png")
    with open(RES / "thresholds.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=["n", "metric", "threshold_density", "threshold_avg_outdegree"])
        w.writeheader()
        w.writerows(thr_rows)

with open(RES / "fit_table.csv", "w", newline="", encoding="utf-8") as f:
    w = csv.DictWriter(f, fieldnames=["algorithm", "group", "type", "n", "m", "metric", "theory", "measured", "ratio"])
    w.writeheader()
    for r in fit_rows:
        w.writerow({k: (f"{v:.6g}" if isinstance(v, float) else v) for k, v in r.items()})
print("Xong: results/summary.csv, results/fit_table.csv, results/thresholds.csv, figures/*.png")
