// graph.hpp — Cấu trúc dữ liệu dùng chung cho cả nhóm (Đề 10).
// Quy ước chung (đã chốt trong "Chuẩn dữ liệu chung"):
//   * Đồ thị CÓ HƯỚNG, đỉnh đánh số 0..n-1, trọng số nguyên kiểu long long.
//   * +∞ (INF)  = đỉnh không tới được từ nguồn.
//   * −∞ (NEG_INF) = đỉnh/cặp bị ảnh hưởng bởi chu trình âm tới được.
//   * INF = LLONG_MAX/4 nên tổng của HAI giá trị bất kỳ trong [−INF, INF]
//     vẫn không tràn số; ta luôn kiểm tra "dist[u] != INF" trước khi cộng.
#pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace sp {

using Weight = long long;
constexpr Weight INF = std::numeric_limits<Weight>::max() / 4;
constexpr Weight NEG_INF = -INF;
constexpr int NO_VERTEX = -1;

struct Edge {
    int u, v;   // cạnh có hướng u -> v
    Weight w;   // trọng số (có thể âm)
};

// Lưu đồ thị đồng thời ở 2 dạng:
//   - edges : danh sách cạnh (Bellman–Ford, Floyd–Warshall duyệt theo cạnh)
//   - adj   : danh sách kề  (Dijkstra duyệt cạnh ra của một đỉnh)
struct Graph {
    int n = 0;
    std::vector<Edge> edges;
    std::vector<std::vector<std::pair<int, Weight>>> adj;

    explicit Graph(int n_ = 0) : n(n_), adj(n_) {}

    void addEdge(int u, int v, Weight w) {
        edges.push_back({u, v, w});
        adj[u].push_back({v, w});
    }
    long long m() const { return static_cast<long long>(edges.size()); }
};

// Bộ đếm phép toán cơ bản. Chỉ được tăng khi thuật toán chạy ở chế độ
// COUNT=true (template), nên khi đo thời gian (COUNT=false) không tốn chi phí.
//   relax   : số lần XÉT nới lỏng một cạnh (phép so sánh dist[u]+w < dist[v])
//   updates : số lần nới lỏng THÀNH CÔNG (phép gán dist[v] mới)
//   heapCmp : số phép so sánh khóa để lấy min (quét mảng hoặc trong heap)
//   passes  : số lượt quét toàn bộ cạnh (Bellman–Ford)
// Phép toán cơ bản (trục tung của đồ thị "số phép toán") = relax + heapCmp.
struct Stats {
    std::uint64_t relax = 0, updates = 0, heapCmp = 0, passes = 0;
    std::uint64_t ops() const { return relax + heapCmp; }
    void add(const Stats& o) {
        relax += o.relax; updates += o.updates; heapCmp += o.heapCmp; passes += o.passes;
    }
};

// Kết quả bài toán MỘT NGUỒN.
struct SSSPResult {
    std::vector<Weight> dist;   // dist[v] ∈ ℤ ∪ {INF, NEG_INF}
    std::vector<int> parent;    // đỉnh đứng trước v trên đường đi tốt nhất
    bool negCycle = false;      // có chu trình âm tới được từ nguồn?
};

// Kết quả bài toán MỌI CẶP — ma trận phẳng n*n (truy cập d[i*n+j]) để
// thân thiện bộ nhớ đệm hơn vector<vector<>>.
struct APSPResult {
    int n = 0;
    std::vector<Weight> dist;
    std::vector<int> next;      // next[i*n+j] = đỉnh kế tiếp i trên đường i->j (Floyd)
    bool negCycle = false;
    Weight at(int i, int j) const { return dist[static_cast<size_t>(i) * n + j]; }
};

// ---------------------------------------------------------------- Vào / ra
// Định dạng tệp (xem README):
//   # dòng chú thích (tùy chọn, có thể nhiều dòng)
//   n m
//   u v w      (m dòng, 0 <= u,v < n)
inline Graph readGraph(std::istream& in) {
    std::string line;
    // bỏ qua các dòng chú thích bắt đầu bằng '#'
    while (in.peek() == '#') std::getline(in, line);
    int n; long long m;
    if (!(in >> n >> m)) throw std::runtime_error("Tep do thi sai dinh dang (thieu n m)");
    Graph g(n);
    g.edges.reserve(static_cast<size_t>(m));
    for (long long i = 0; i < m; ++i) {
        int u, v; Weight w;
        if (!(in >> u >> v >> w)) throw std::runtime_error("Tep do thi thieu canh");
        if (u < 0 || u >= n || v < 0 || v >= n) throw std::runtime_error("Dinh ngoai pham vi");
        g.addEdge(u, v, w);
    }
    return g;
}

inline Graph readGraphFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Khong mo duoc tep: " + path);
    return readGraph(f);
}

inline void writeGraph(std::ostream& out, const Graph& g, const std::string& comment = "") {
    if (!comment.empty()) out << "# " << comment << '\n';
    out << g.n << ' ' << g.m() << '\n';
    for (const Edge& e : g.edges) out << e.u << ' ' << e.v << ' ' << e.w << '\n';
}

inline std::string fmtDist(Weight d) {
    if (d >= INF) return "INF";
    if (d <= NEG_INF) return "-INF";
    return std::to_string(d);
}

// Truy vết đường đi s -> t từ mảng parent. Trả về rỗng nếu không có đường
// hữu hạn (t không tới được hoặc dist[t] = −∞).
inline std::vector<int> buildPath(const SSSPResult& r, int s, int t) {
    std::vector<int> path;
    if (r.dist[t] >= INF || r.dist[t] <= NEG_INF) return path;
    for (int v = t; v != NO_VERTEX; v = r.parent[v]) {
        path.push_back(v);
        if (v == s) break;
        if (static_cast<int>(path.size()) > static_cast<int>(r.dist.size())) return {};  // phòng vòng lặp
    }
    if (path.back() != s) return {};
    return std::vector<int>(path.rbegin(), path.rend());
}

}  // namespace sp
