// generator.hpp — Sinh đồ thị ngẫu nhiên CÓ SEED CỐ ĐỊNH (tái tạo được).
// Dùng bộ sinh SplitMix64 tự cài thay vì std::uniform_int_distribution vì
// phân phối của STL phụ thuộc thư viện (libc++ vs libstdc++) => cùng seed có
// thể ra dữ liệu khác nhau trên máy khác. SplitMix64 + phép mod cho kết quả
// giống hệt nhau trên mọi trình biên dịch.
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace sp {

class Rng {
public:
    explicit Rng(std::uint64_t seed) : s_(seed) {}
    std::uint64_t next() {                     // SplitMix64
        std::uint64_t z = (s_ += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    long long uniform(long long lo, long long hi) {  // số nguyên trong [lo, hi]
        return lo + static_cast<long long>(next() % static_cast<std::uint64_t>(hi - lo + 1));
    }
    double real01() { return (next() >> 11) * (1.0 / 9007199254740992.0); }  // [0,1)
private:
    std::uint64_t s_;
};

// Hash FNV-1a của tên tệp => seed: mỗi bộ test có seed riêng, cố định.
inline std::uint64_t seedFromName(const std::string& name, std::uint64_t base = 20251209ULL) {
    std::uint64_t h = 1469598103934665603ULL ^ base;
    for (unsigned char c : name) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

inline std::vector<int> randomPermutation(int n, Rng& rng) {
    std::vector<int> p(n);
    for (int i = 0; i < n; ++i) p[i] = i;
    for (int i = n - 1; i > 0; --i) std::swap(p[i], p[rng.uniform(0, i)]);  // Fisher–Yates
    return p;
}

// Chu trình "xương sống" đi qua mọi đỉnh theo một hoán vị ngẫu nhiên => đồ
// thị liên thông mạnh, mọi đỉnh tới được từ nguồn 0 (Dijkstra phải làm đủ việc).
inline std::vector<int> addBackbone(Graph& g, Rng& rng, Weight wmin, Weight wmax) {
    std::vector<int> perm = randomPermutation(g.n, rng);
    std::vector<int> succ(g.n);
    for (int i = 0; i < g.n; ++i) {
        int u = perm[i], v = perm[(i + 1) % g.n];
        succ[u] = v;
        if (g.n > 1) g.addEdge(u, v, rng.uniform(wmin, wmax));
    }
    return succ;
}

// Đồ thị THƯA: n cạnh xương sống + (m - n) cạnh ngẫu nhiên u != v.
inline Graph genSparse(int n, long long m, std::uint64_t seed, Weight wmin = 1, Weight wmax = 1000) {
    Rng rng(seed);
    Graph g(n);
    g.edges.reserve(static_cast<size_t>(m));
    addBackbone(g, rng, wmin, wmax);
    while (g.m() < m) {
        int u = static_cast<int>(rng.uniform(0, n - 1));
        int v = static_cast<int>(rng.uniform(0, n - 1));
        if (u != v) g.addEdge(u, v, rng.uniform(wmin, wmax));
    }
    return g;
}

// Đồ thị theo MẬT ĐỘ p: mỗi cặp có thứ tự (u, v), u != v, có cạnh với xác suất p
// (không trùng cạnh xương sống). Số cạnh kỳ vọng ≈ n + p·(n(n-1) - n).
inline Graph genDensity(int n, double p, std::uint64_t seed, Weight wmin = 1, Weight wmax = 1000) {
    Rng rng(seed);
    Graph g(n);
    std::vector<int> succ = addBackbone(g, rng, wmin, wmax);
    for (int u = 0; u < n; ++u)
        for (int v = 0; v < n; ++v)
            if (u != v && v != succ[u] && rng.real01() < p) g.addEdge(u, v, rng.uniform(wmin, wmax));
    return g;
}

// Đổi trọng số bằng THẾ (potential) h: w' = w + h(u) - h(v). Mọi chu trình giữ
// nguyên tổng trọng số (>= 0) nên KHÔNG có chu trình âm, nhưng xuất hiện cạnh âm.
inline void applyPotential(Graph& g, std::uint64_t seed, Weight hmax = 1000) {
    Rng rng(seed ^ 0xABCDEFULL);
    std::vector<Weight> h(g.n);
    for (Weight& x : h) x = rng.uniform(0, hmax);
    Graph out(g.n);
    for (const Edge& e : g.edges) out.addEdge(e.u, e.v, e.w + h[e.u] - h[e.v]);
    g = std::move(out);
}

// Chuỗi 0 -> 1 -> ... -> n-1 cho Bellman–Ford.
//   reverse = true : cạnh liệt kê theo thứ tự NGƯỢC (n-2 -> n-1 trước, 0 -> 1 sau)
//                    => mỗi lượt chỉ "đẩy" được thêm 1 đỉnh => cần đủ n-1 lượt (XẤU NHẤT).
//   reverse = false: thứ tự xuôi => 1 lượt là xong, lượt 2 dừng sớm (TỐT NHẤT).
inline Graph genChain(int n, bool reverse, std::uint64_t seed) {
    Rng rng(seed);
    std::vector<Weight> w(n > 0 ? n - 1 : 0);
    for (Weight& x : w) x = rng.uniform(1, 1000);
    Graph g(n);
    if (reverse) for (int i = n - 2; i >= 0; --i) g.addEdge(i, i + 1, w[i]);
    else         for (int i = 0; i <= n - 2; ++i) g.addEdge(i, i + 1, w[i]);
    return g;
}

// DAG đầy đủ làm XẤU NHẤT cho Dijkstra heap: với k < j đặt w(k,j) = 2j - 1 - 2k.
// Khi đó đỉnh được chốt theo thứ tự 0,1,2,... với dist(k) = k, và mỗi lần chốt k
// thì MỌI j > k đều được giảm khóa (vì k + w(k,j) = 2j-1-k giảm dần theo k)
// => đúng m = n(n-1)/2 lần decrease-key. Đỉnh 1..n-1 được đánh nhãn lại ngẫu nhiên
// (đỉnh 0 giữ nguyên làm nguồn) và thứ tự cạnh xáo trộn để có 5 bộ khác nhau.
inline Graph genDijkstraWorst(int n, std::uint64_t seed) {
    Rng rng(seed);
    std::vector<int> perm = randomPermutation(n - 1, rng);
    std::vector<int> label(n);
    label[0] = 0;
    for (int i = 1; i < n; ++i) label[i] = perm[i - 1] + 1;
    std::vector<Edge> es;
    es.reserve(static_cast<size_t>(n) * (n - 1) / 2);
    for (int k = 0; k < n; ++k)
        for (int j = k + 1; j < n; ++j) es.push_back({label[k], label[j], 2LL * j - 1 - 2LL * k});
    for (size_t i = es.size(); i > 1; --i) std::swap(es[i - 1], es[rng.uniform(0, static_cast<long long>(i) - 1)]);
    Graph g(n);
    g.edges.reserve(es.size());
    for (const Edge& e : es) g.addEdge(e.u, e.v, e.w);
    return g;
}

// Đồ thị nhỏ ngẫu nhiên tổng quát (cho kiểm thử): mỗi cặp có thứ tự có cạnh
// với xác suất p, trọng số trong [wmin, wmax] (có thể âm), cho phép khuyên.
inline Graph genSmallRandom(int n, double p, Weight wmin, Weight wmax, Rng& rng) {
    Graph g(n);
    for (int u = 0; u < n; ++u)
        for (int v = 0; v < n; ++v)
            if (rng.real01() < p) g.addEdge(u, v, rng.uniform(wmin, wmax));
    return g;
}

}  // namespace sp
