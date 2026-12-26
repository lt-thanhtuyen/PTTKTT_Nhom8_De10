// brute_force.hpp — "Oracle" VÉT CẠN / QUAY LUI cho đồ thị rất nhỏ (n <= 9).
// Liệt kê MỌI đường đi ĐƠN từ s bằng quay lui và lấy độ dài nhỏ nhất tới
// từng đỉnh. Đúng khi không có chu trình âm tới được (khi đó luôn tồn tại
// đường tối ưu là đường đơn). Độ phức tạp O(n!) — chỉ dùng để kiểm thử.
#pragma once
#include <vector>

#include "graph.hpp"

namespace sp {

namespace detail {
inline void bruteDfs(const Graph& g, int u, Weight len, std::vector<char>& onPath,
                     std::vector<Weight>& best) {
    if (len < best[u]) best[u] = len;
    for (const auto& [v, w] : g.adj[u]) {
        if (onPath[v]) continue;      // giữ đường đi đơn
        onPath[v] = 1;
        bruteDfs(g, v, len + w, onPath, best);
        onPath[v] = 0;                // quay lui
    }
}
}  // namespace detail

inline std::vector<Weight> bruteForceSSSP(const Graph& g, int s) {
    std::vector<Weight> best(g.n, INF);
    std::vector<char> onPath(g.n, 0);
    onPath[s] = 1;
    detail::bruteDfs(g, s, 0, onPath, best);
    return best;
}

}  // namespace sp
