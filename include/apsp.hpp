// apsp.hpp — Mọi cặp bằng cách chạy Dijkstra từ n nguồn.
//
// * repeatedDijkstra: n lần Dijkstra (bản mảng: Θ(n³ + nm); bản heap:
//   O(n (n+m) log n)). Chỉ đúng khi mọi trọng số >= 0.
#pragma once
#include <vector>

#include "bellman_ford.hpp"
#include "dijkstra.hpp"
#include "graph.hpp"

namespace sp
{

    enum class DijkstraKind
    {
        Array,
        Heap
    };

    template <bool COUNT = false>
    APSPResult repeatedDijkstra(const Graph &g, DijkstraKind kind, Stats *st = nullptr)
    {
        const size_t N = static_cast<size_t>(g.n);
        APSPResult r;
        r.n = g.n;
        r.dist.resize(N * N);
        for (int s = 0; s < g.n; ++s)
        {
            SSSPResult one = (kind == DijkstraKind::Array) ? dijkstraArray<COUNT>(g, s, st)
                                                           : dijkstraHeap<COUNT>(g, s, st);
            std::copy(one.dist.begin(), one.dist.end(), r.dist.begin() + s * N);
        }
        return r;
    }
} // namespace sp
