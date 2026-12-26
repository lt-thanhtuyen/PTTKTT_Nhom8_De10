// dijkstra.hpp — Dijkstra (chiến lược THAM LAM), phụ trách: Trí.
// Điều kiện đúng: mọi trọng số w(u,v) >= 0.
//
// Khung chung cho cả hai bản:
//   dist[s] = 0, dist[v] = INF (v != s)
//   lặp: chọn đỉnh u CHƯA CHỐT có dist nhỏ nhất  <-- chỗ hai bản khác nhau
//        chốt u (done[u] = true)
//        với mỗi cạnh (u,v,w): nếu dist[u] + w < dist[v] thì nới lỏng
//
//   * dijkstraArray : lấy min bằng quét mảng     -> Θ(n² + m)
//   * dijkstraHeap  : lấy min bằng heap có chỉ mục -> O((n + m) log n)
//
// Tham số template COUNT: true = đếm phép toán (vào Stats), false = chạy
// nhanh để đo thời gian. trace != nullptr: in bảng chạy tay sau mỗi lượt.
#pragma once
#include <ostream>
#include <string>
#include <vector>

#include "graph.hpp"
#include "indexed_heap.hpp"
#include "trace.hpp"

namespace sp {

template <bool COUNT = false>
SSSPResult dijkstraArray(const Graph& g, int s, Stats* st = nullptr, std::ostream* trace = nullptr) {
    const int n = g.n;
    SSSPResult r;
    r.dist.assign(n, INF);
    r.parent.assign(n, NO_VERTEX);
    std::vector<char> done(n, 0);
    r.dist[s] = 0;
    if (trace) { traceHeader(*trace, n, "Luot/chot"); traceRow(*trace, "khoi tao", r.dist); }

    for (int iter = 0; iter < n; ++iter) {
        // 1) Quét mảng tìm u chưa chốt có dist nhỏ nhất: n - iter phép so sánh.
        int u = NO_VERTEX;
        for (int v = 0; v < n; ++v) {
            if (done[v]) continue;
            if constexpr (COUNT) ++st->heapCmp;
            if (u == NO_VERTEX || r.dist[v] < r.dist[u]) u = v;  // hòa: giữ chỉ số nhỏ hơn
        }
        // Mọi đỉnh còn lại có dist = INF => không tới được, dừng sớm.
        if (u == NO_VERTEX || r.dist[u] == INF) break;
        done[u] = 1;  // 2) chốt u: theo bất biến, dist[u] đã tối ưu

        // 3) Nới lỏng các cạnh ra của u.
        for (const auto& [v, w] : g.adj[u]) {
            if constexpr (COUNT) ++st->relax;
            if (!done[v] && r.dist[u] + w < r.dist[v]) {
                r.dist[v] = r.dist[u] + w;
                r.parent[v] = u;
                if constexpr (COUNT) ++st->updates;
            }
        }
        if (trace) traceRow(*trace, std::to_string(iter + 1) + ": chot v" + std::to_string(u), r.dist);
    }
    if (trace) traceParent(*trace, "parent", r.parent);
    return r;
}

template <bool COUNT = false>
SSSPResult dijkstraHeap(const Graph& g, int s, Stats* st = nullptr, std::ostream* trace = nullptr) {
    const int n = g.n;
    SSSPResult r;
    r.dist.assign(n, INF);
    r.parent.assign(n, NO_VERTEX);
    std::vector<char> done(n, 0);
    IndexedMinHeap<COUNT> pq(n, COUNT ? &st->heapCmp : nullptr);

    r.dist[s] = 0;
    pq.push(s, 0);  // chỉ đỉnh ĐÃ CHẠM TỚI mới vào heap => đỉnh không tới được không tốn log n
    if (trace) { traceHeader(*trace, n, "Luot/chot"); traceRow(*trace, "khoi tao", r.dist); }
    int iter = 0;

    while (!pq.empty()) {
        int u = pq.popMin();          // O(log n)
        done[u] = 1;
        for (const auto& [v, w] : g.adj[u]) {
            if constexpr (COUNT) ++st->relax;
            if (!done[v] && r.dist[u] + w < r.dist[v]) {
                r.dist[v] = r.dist[u] + w;
                r.parent[v] = u;
                if constexpr (COUNT) ++st->updates;
                if (pq.contains(v)) pq.decreaseKey(v, r.dist[v]);  // O(log n)
                else                pq.push(v, r.dist[v]);         // O(log n)
                if (trace) *trace << "    giam khoa/them v" << v << " -> " << r.dist[v] << '\n';
            }
        }
        if (trace) traceRow(*trace, std::to_string(++iter) + ": chot v" + std::to_string(u), r.dist);
    }
    if (trace) traceParent(*trace, "parent", r.parent);
    return r;
}

}  // namespace sp
