// floyd_warshall.hpp — Floyd–Warshall (chiến lược QUY HOẠCH ĐỘNG), phụ trách: Tuyền.
// Bài toán MỌI CẶP, cho phép cạnh âm, đánh dấu −∞ cho các cặp bị ảnh hưởng
// bởi chu trình âm.
//
// Trạng thái: D_k[i][j] = độ dài đường đi ngắn nhất i -> j chỉ dùng các đỉnh
// TRUNG GIAN thuộc {0, 1, ..., k-1}.
//     D_0[i][j] = 0 nếu i = j;  min w(i,j) nếu có cạnh;  +∞ nếu không.
//     D_{k+1}[i][j] = min( D_k[i][j],                 // đường tối ưu KHÔNG đi qua k
//                          D_k[i][k] + D_k[k][j] )    // đường tối ưu ĐI QUA k (đúng 1 lần)
// Vòng k phải nằm NGOÀI CÙNG: khi tính tầng k+1 ta cần toàn bộ tầng k đã xong.
// Cập nhật tại chỗ trên một ma trận vẫn đúng vì ở vòng k hàng k và cột k
// không đổi (D[k][k] = 0 nếu không có chu trình âm qua k).
//
// next[i][j] = đỉnh đi ngay sau i trên đường tốt nhất i -> j (để truy vết).
#pragma once
#include <ostream>
#include <string>
#include <vector>

#include "graph.hpp"
#include "trace.hpp"

namespace sp {

template <bool COUNT = false>
APSPResult floydWarshall(const Graph& g, Stats* st = nullptr, std::ostream* trace = nullptr) {
    const int n = g.n;
    const size_t N = static_cast<size_t>(n);
    APSPResult r;
    r.n = n;
    r.dist.assign(N * N, INF);
    r.next.assign(N * N, NO_VERTEX);
    Weight* D = r.dist.data();
    int* NX = r.next.data();

    // Khởi tạo D_0 và next.
    for (int i = 0; i < n; ++i) { D[i * N + i] = 0; NX[i * N + i] = i; }
    for (const Edge& e : g.edges) {            // cạnh song song: lấy min
        size_t id = e.u * N + e.v;
        if (e.w < D[id]) { D[id] = e.w; NX[id] = e.v; }
    }
    auto dump = [&](const std::string& title) {
        *trace << title << '\n';
        for (int i = 0; i < n; ++i)
            traceRow(*trace, "  hang " + std::to_string(i),
                     std::vector<Weight>(r.dist.begin() + i * N, r.dist.begin() + (i + 1) * N));
    };
    if (trace) { traceHeader(*trace, n, "D_0"); dump("Ma tran ban dau D_0:"); }

    // Ba vòng lặp: k (đỉnh trung gian) ngoài cùng.
    for (int k = 0; k < n; ++k) {
        const Weight* Dk = D + k * N;         // hàng k
        for (int i = 0; i < n; ++i) {
            const Weight dik = D[i * N + k];
            if (dik == INF) continue;          // bỏ qua INF: i không tới được k
            Weight* Di = D + i * N;
            int* NXi = NX + i * N;
            for (int j = 0; j < n; ++j) {
                if (Dk[j] == INF) continue;    // k không tới được j
                if constexpr (COUNT) ++st->relax;
                Weight cand = dik + Dk[j];
                if (cand < NEG_INF) cand = NEG_INF;  // kẹp: tránh tràn số khi có chu trình âm
                if (cand < Di[j]) {
                    Di[j] = cand;
                    NXi[j] = NXi[k];           // đi i -> ... -> k -> ... -> j: bước đầu như i -> k
                    if constexpr (COUNT) ++st->updates;
                }
            }
        }
        if (trace) dump("Sau k = " + std::to_string(k) + " (cho phep trung gian {0.." + std::to_string(k) + "}):");
    }

    // Đánh dấu −∞: nếu D[t][t] < 0 thì t nằm trên chu trình âm; mọi cặp (i,j)
    // với i tới được t và t tới được j có độ dài không bị chặn dưới.
    std::vector<int> negVerts;
    for (int t = 0; t < n; ++t) if (D[t * N + t] < 0) negVerts.push_back(t);
    if (!negVerts.empty()) {
        r.negCycle = true;
        for (int t : negVerts)
            for (int i = 0; i < n; ++i) {
                if (D[i * N + t] == INF) continue;
                for (int j = 0; j < n; ++j)
                    if (D[t * N + j] != INF) { D[i * N + j] = NEG_INF; NX[i * N + j] = NO_VERTEX; }
            }
        if (trace) dump("Sau khi danh dau -INF:");
    }
    return r;
}

// Truy vết đường i -> j bằng ma trận next. Rỗng nếu không có đường hữu hạn.
inline std::vector<int> floydPath(const APSPResult& r, int i, int j) {
    std::vector<int> path;
    Weight d = r.at(i, j);
    if (d >= INF || d <= NEG_INF) return path;
    path.push_back(i);
    while (i != j) {
        i = r.next[static_cast<size_t>(i) * r.n + j];
        if (i == NO_VERTEX || static_cast<int>(path.size()) > r.n) return {};
        path.push_back(i);
    }
    return path;
}

}  // namespace sp
