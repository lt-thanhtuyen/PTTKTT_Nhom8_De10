// bellman_ford.hpp — Bellman–Ford (chiến lược QUY HOẠCH ĐỘNG), phụ trách: Hùng.
// Cho phép cạnh âm; phát hiện chu trình âm TỚI ĐƯỢC từ nguồn.
//
// Ý tưởng quy hoạch động: gọi d_k(v) = độ dài đường đi ngắn nhất từ s tới v
// dùng TỐI ĐA k cạnh. Khi đó
//     d_0(s) = 0, d_0(v) = +∞ (v != s)
//     d_k(v) = min( d_{k-1}(v),  min_{(u,v)∈E} d_{k-1}(u) + w(u,v) )
// Nếu không có chu trình âm tới được, đường tối ưu là đường ĐƠN nên có
// <= n-1 cạnh  =>  d_{n-1} là đáp án. Cài đặt dùng MỘT mảng dist (nới lỏng
// tại chỗ), sau lượt k ta có dist[v] <= d_k(v) — vẫn đúng và hội tụ nhanh hơn.
//
// Ba pha:
//   (1) tối đa n-1 lượt nới lỏng, DỪNG SỚM nếu một lượt không đổi gì;
//   (2) thêm 1 lượt: cạnh nào còn nới lỏng được => có chu trình âm tới được;
//   (3) lan −∞: mọi đỉnh tới được từ các đỉnh đó (theo cạnh ra) nhận NEG_INF.
#pragma once
#include <ostream>
#include <queue>
#include <string>
#include <vector>

#include "graph.hpp"
#include "trace.hpp"

namespace sp {

template <bool COUNT = false>
SSSPResult bellmanFord(const Graph& g, int s, Stats* st = nullptr, std::ostream* trace = nullptr) {
    const int n = g.n;
    SSSPResult r;
    r.dist.assign(n, INF);
    r.parent.assign(n, NO_VERTEX);
    r.dist[s] = 0;
    if (trace) { traceHeader(*trace, n, "Luot"); traceRow(*trace, "khoi tao", r.dist); }

    // (1) Tối đa n-1 lượt.
    bool changed = true;
    for (int pass = 1; pass <= n - 1 && changed; ++pass) {
        changed = false;
        if constexpr (COUNT) ++st->passes;
        for (const Edge& e : g.edges) {
            if constexpr (COUNT) ++st->relax;
            // Chặn cộng INF: đỉnh u chưa tới được thì không nới lỏng từ u.
            if (r.dist[e.u] != INF && r.dist[e.u] + e.w < r.dist[e.v]) {
                r.dist[e.v] = r.dist[e.u] + e.w;
                r.parent[e.v] = e.u;
                changed = true;
                if constexpr (COUNT) ++st->updates;
            }
        }
        if (trace) traceRow(*trace, "sau luot " + std::to_string(pass), r.dist);
    }
    if (trace) traceParent(*trace, "parent", r.parent);
    // Nếu dừng sớm (lượt cuối không đổi) thì chắc chắn không có chu trình âm tới được.
    if (!changed) return r;

    // (2) Lượt kiểm tra thứ n.
    std::queue<int> q;
    std::vector<char> neg(n, 0);
    if constexpr (COUNT) ++st->passes;
    for (const Edge& e : g.edges) {
        if constexpr (COUNT) ++st->relax;
        if (r.dist[e.u] != INF && r.dist[e.u] + e.w < r.dist[e.v] && !neg[e.v]) {
            neg[e.v] = 1;
            q.push(e.v);
        }
    }
    if (q.empty()) return r;
    r.negCycle = true;

    // (3) BFS theo cạnh ra để lan −∞ tới mọi đỉnh bị ảnh hưởng.
    while (!q.empty()) {
        int u = q.front(); q.pop();
        r.dist[u] = NEG_INF;
        r.parent[u] = NO_VERTEX;
        for (const auto& [v, w] : g.adj[u]) {
            (void)w;
            if (!neg[v]) { neg[v] = 1; q.push(v); }
        }
    }
    if (trace) traceRow(*trace, "sau lan -INF", r.dist);
    return r;
}

}  // namespace sp
