#!/usr/bin/env python3
"""draw_diagrams.py — Vẽ sơ đồ cho báo cáo: đồ thị ví dụ chạy tay và lưu đồ giải thuật.
Dùng: .venv/bin/python scripts/draw_diagrams.py   -> figures/diagram_*.png
"""
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch  # noqa: E402

FIG = Path(__file__).resolve().parent.parent / "figures"
FIG.mkdir(exist_ok=True)


def draw_graph(name, title, pos, edges, highlight=(), red_nodes=(), gray_nodes=(), labels=None, size=(5, 3.6)):
    fig, ax = plt.subplots(figsize=size)
    pairs = {(u, v) for u, v, _ in edges}
    for u, v, w in edges:
        x1, y1 = pos[u]
        x2, y2 = pos[v]
        rad = 0.25 if (v, u) in pairs else 0.0
        col = "#d62728" if (u, v) in highlight else "#444"
        if u == v:  # khuyên
            ax.add_patch(FancyArrowPatch((x1 - 0.1, y1 + 0.18), (x1 + 0.1, y1 + 0.18),
                                         connectionstyle="arc3,rad=-2.2", arrowstyle="-|>", mutation_scale=12, color=col))
            ax.text(x1, y1 + 0.55, str(w), ha="center", fontsize=9, color=col)
            continue
        ax.add_patch(FancyArrowPatch((x1, y1), (x2, y2), connectionstyle=f"arc3,rad={rad}", arrowstyle="-|>",
                                     mutation_scale=14, color=col, lw=1.6 if col != "#444" else 1.1,
                                     shrinkA=14, shrinkB=14))
        mx, my = (x1 + x2) / 2, (y1 + y2) / 2
        dx, dy = x2 - x1, y2 - y1
        off = 0.12 + rad * 0.9
        ax.text(mx - dy * off / max((dx * dx + dy * dy) ** 0.5, 1e-9) * 1.6, my + dx * off / max((dx * dx + dy * dy) ** 0.5, 1e-9) * 1.6,
                str(w), ha="center", va="center", fontsize=9, color=col,
                bbox=dict(boxstyle="round,pad=0.1", fc="white", ec="none"))
    for v, (x, y) in pos.items():
        fc = "#ffd6d6" if v in red_nodes else "#e0e0e0" if v in gray_nodes else "#dbe9ff"
        ax.add_patch(plt.Circle((x, y), 0.17, fc=fc, ec="#1f3b73", lw=1.4, zorder=3))
        ax.text(x, y, labels[v] if labels else str(v), ha="center", va="center", fontsize=10, zorder=4, weight="bold")
    xs = [p[0] for p in pos.values()]
    ys = [p[1] for p in pos.values()]
    ax.set_xlim(min(xs) - 0.5, max(xs) + 0.5)
    ax.set_ylim(min(ys) - 0.5, max(ys) + 0.7)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.set_title(title, fontsize=10)
    fig.tight_layout()
    fig.savefig(FIG / f"diagram_{name}.png", dpi=160)
    plt.close(fig)
    print("  da ve", name)


# Ví dụ 1 — Dijkstra
draw_graph("ex1", "VD1 (Dijkstra): cạnh đỏ = cây đường đi ngắn nhất, đỉnh 5 không tới được",
           {0: (0, 1), 1: (1.5, 2), 2: (1.5, 0), 3: (3, 2), 4: (3, 0), 5: (4.2, 1)},
           [(0, 1, 7), (0, 2, 3), (2, 1, 2), (1, 3, 2), (2, 3, 8), (3, 4, 1), (2, 4, 9)],
           highlight={(0, 2), (2, 1), (1, 3), (3, 4)}, gray_nodes={5})
# Ví dụ 2 — phản ví dụ
draw_graph("ex2", "VD2 (phản ví dụ): cạnh âm 2→1 làm Dijkstra sai",
           {0: (0, 1), 1: (1.5, 2), 2: (1.5, 0), 3: (3, 2)},
           [(0, 1, 2), (0, 2, 3), (2, 1, -2), (1, 3, 1)], highlight={(2, 1)}, size=(4.6, 3.4))
# Ví dụ 3 — Bellman–Ford (CLRS 24.4)
draw_graph("ex3", "VD3 (Bellman–Ford): s,t,x,y,z = 0..4, có cạnh âm",
           {0: (0, 1), 1: (1.5, 2), 2: (3.2, 2), 3: (1.5, 0), 4: (3.2, 0)},
           [(0, 1, 6), (0, 3, 7), (1, 2, 5), (1, 3, 8), (1, 4, -4), (2, 1, -2), (3, 2, -3), (3, 4, 9), (4, 0, 2), (4, 2, 7)],
           highlight={(0, 3), (3, 2), (2, 1), (1, 4)}, size=(5.2, 3.8))
# Ví dụ 4 — chu trình âm
draw_graph("ex4", "VD4: chu trình âm 1→2→3→1 (tới được) và 5⇄6 (không tới được)",
           {0: (0, 1), 1: (1.4, 1.8), 2: (2.8, 1.8), 3: (2.1, 0.6), 4: (3.6, 0.6), 5: (0.4, -0.6), 6: (1.8, -0.6), 7: (0, 2.4)},
           [(0, 1, 1), (1, 2, -1), (2, 3, -1), (3, 1, 1), (3, 4, 2), (5, 6, -5), (6, 5, 1), (0, 7, 4)],
           highlight={(1, 2), (2, 3), (3, 1)}, red_nodes={1, 2, 3, 4}, gray_nodes={5, 6}, size=(5.4, 4))
# Ví dụ 5 — Floyd
draw_graph("ex5", "VD5 (Floyd–Warshall) 4 đỉnh",
           {0: (0, 2), 1: (2, 2), 2: (2, 0), 3: (0, 0)},
           [(0, 1, 3), (0, 3, 7), (1, 0, 8), (1, 2, 2), (2, 0, 5), (2, 3, 1), (3, 0, 2)], size=(4.4, 3.8))
# Ví dụ 6 — Floyd đường chéo âm
draw_graph("ex6", "VD6: chu trình âm 1⇄2 (tổng −1) ⇒ D[1][1], D[2][2] < 0",
           {0: (0, 1), 1: (1.5, 1), 2: (3, 1), 3: (4.5, 1)},
           [(0, 1, 1), (1, 2, -2), (2, 1, 1), (2, 3, 1)], highlight={(1, 2), (2, 1)}, red_nodes={1, 2}, size=(5.4, 2.4))
# Bellman–Ford xấu nhất: chuỗi quét ngược
draw_graph("chain", "Chuỗi cho Bellman–Ford: thứ tự cạnh e1=(3→4), e2=(2→3), e3=(1→2), e4=(0→1) ⇒ cần n−1 lượt",
           {i: (i * 1.3, 0) for i in range(5)}, [(i, i + 1, f"e{4 - i}") for i in range(4)], size=(6.4, 1.8))


def flowchart(name, title, boxes, loops):
    """boxes: list (text, kind) kind ∈ {'start','proc','dec'}; loops: list (from_idx, to_idx, label)."""
    h = 0.9
    fig, ax = plt.subplots(figsize=(5.4, 0.95 * len(boxes) + 0.6))
    ys = [-(i * h * 1.25) for i in range(len(boxes))]
    for i, ((text, kind), y) in enumerate(zip(boxes, ys)):
        fc = {"start": "#e6f2e6", "proc": "#dbe9ff", "dec": "#fff1cc"}[kind]
        style = "round,pad=0.06" if kind != "dec" else "round4,pad=0.06"
        ax.add_patch(FancyBboxPatch((-2.0, y - 0.3), 4.0, 0.6, boxstyle=style,
                                    fc=fc, ec="#333", lw=1))
        ax.text(0, y, text, ha="center", va="center", fontsize=8.5)
        if i + 1 < len(boxes):
            ax.add_patch(FancyArrowPatch((0, y - 0.37), (0, ys[i + 1] + 0.37), arrowstyle="-|>", mutation_scale=12))
    for k, (a, b, lab) in enumerate(loops):
        x = 2.35 + 0.45 * k
        # đường gấp khúc: sang phải -> dọc -> mũi tên quay vào hộp đích
        ax.plot([2.1, x, x], [ys[a], ys[a], ys[b]], color="#c0392b", lw=1.2)
        ax.add_patch(FancyArrowPatch((x, ys[b]), (2.1, ys[b]), arrowstyle="-|>", mutation_scale=12, color="#c0392b"))
        ax.text(x + 0.12, (ys[a] + ys[b]) / 2, lab, fontsize=7.5, color="#c0392b", rotation=90, va="center")
    ax.set_xlim(-2.4, 4.2)
    ax.set_ylim(ys[-1] - 0.7, 0.7)
    ax.axis("off")
    ax.set_title(title, fontsize=10)
    fig.tight_layout()
    fig.savefig(FIG / f"diagram_flow_{name}.png", dpi=160)
    plt.close(fig)
    print("  da ve flow", name)


flowchart("dijkstra", "Lưu đồ Dijkstra (tham lam)", [
    ("Bắt đầu: dist[s]=0, dist[v]=+∞, done[v]=false", "start"),
    ("Chọn u chưa chốt có dist[u] nhỏ nhất\n(quét mảng Θ(n) | heap O(log n))", "proc"),
    ("u không tồn tại hoặc dist[u] = +∞ ?", "dec"),
    ("Chốt u: done[u] = true", "proc"),
    ("Với mỗi cạnh (u,v,w): nếu dist[u]+w < dist[v]\nthì dist[v]=dist[u]+w, parent[v]=u", "proc"),
    ("Kết thúc: trả về dist, parent", "start"),
], [(4, 1, "lặp lại"), (2, 5, "có → dừng")])
flowchart("bellman", "Lưu đồ Bellman–Ford (quy hoạch động)", [
    ("Bắt đầu: dist[s]=0, dist[v]=+∞", "start"),
    ("Lượt i = 1..n−1: nới lỏng MỌI cạnh\n(bỏ qua cạnh có dist[u] = +∞)", "proc"),
    ("Lượt vừa rồi không đổi gì ?", "dec"),
    ("Lượt thứ n: cạnh nào còn nới lỏng được\n⇒ đỉnh đích bị chu trình âm ảnh hưởng", "proc"),
    ("BFS theo cạnh ra: lan −∞", "proc"),
    ("Kết thúc: dist (hữu hạn / +∞ / −∞), parent", "start"),
], [(2, 1, "chưa → lượt tiếp"), (2, 5, "có → dừng sớm")])
flowchart("floyd", "Lưu đồ Floyd–Warshall (quy hoạch động)", [
    ("Bắt đầu: D[i][i]=0, D[u][v]=min w(u,v), còn lại +∞\nnext[u][v]=v", "start"),
    ("k = 0..n−1 (đỉnh trung gian, vòng NGOÀI CÙNG)", "proc"),
    ("Với mọi i, j: nếu D[i][k]+D[k][j] < D[i][j]\nthì D[i][j] = D[i][k]+D[k][j], next[i][j]=next[i][k]", "proc"),
    ("Có t với D[t][t] < 0 ?", "dec"),
    ("Đánh dấu D[i][j] = −∞ nếu i ⇝ t và t ⇝ j", "proc"),
    ("Kết thúc: ma trận D, next (truy vết)", "start"),
], [(2, 1, "k+1")])
