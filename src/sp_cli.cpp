// sp_cli.cpp — Chạy MỘT giải thuật trên MỘT tệp đồ thị (dùng khi vấn đáp / chạy tay).
// Dùng:  ./bin/sp <giai_thuat> <tep_do_thi> [nguon=0] [--trace] [--stats]
//   giai_thuat: dijkstra_array | dijkstra_heap | bellman_ford | floyd_warshall
//               | n_dijkstra_heap
//   --trace : in bảng dist/parent sau mỗi lượt (đồ thị nhỏ)
//   --stats : in số phép toán cơ bản
#include <iostream>
#include <string>

#include "apsp.hpp"
#include "bellman_ford.hpp"
#include "dijkstra.hpp"
#include "floyd_warshall.hpp"

using namespace sp;

static void printSSSP(const Graph& g, const SSSPResult& r, int s) {
    std::cout << "Nguon " << s << (r.negCycle ? "  (CO chu trinh am toi duoc)" : "") << '\n';
    for (int v = 0; v < g.n; ++v) {
        std::cout << "  dist[" << v << "] = " << fmtDist(r.dist[v]);
        std::vector<int> p = buildPath(r, s, v);
        if (!p.empty()) {
            std::cout << "   duong: ";
            for (size_t i = 0; i < p.size(); ++i) std::cout << (i ? " -> " : "") << p[i];
        }
        std::cout << '\n';
    }
}

static void printAPSP(const APSPResult& r, bool withPath) {
    std::cout << "Ma tran khoang cach" << (r.negCycle ? " (CO chu trinh am)" : "") << ":\n";
    traceHeader(std::cout, r.n, "");
    for (int i = 0; i < r.n; ++i)
        traceRow(std::cout, "  tu " + std::to_string(i),
                 std::vector<Weight>(r.dist.begin() + static_cast<size_t>(i) * r.n,
                                     r.dist.begin() + static_cast<size_t>(i + 1) * r.n));
    if (withPath && !r.next.empty())
        for (int i = 0; i < r.n; ++i)
            for (int j = 0; j < r.n; ++j) {
                auto p = floydPath(r, i, j);
                if (p.size() < 2) continue;
                std::cout << "  " << i << "->" << j << ": ";
                for (size_t k = 0; k < p.size(); ++k) std::cout << (k ? " -> " : "") << p[k];
                std::cout << '\n';
            }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Dung: sp <giai_thuat> <tep> [nguon] [--trace] [--stats]\n";
        return 1;
    }
    std::string algo = argv[1];
    Graph g = readGraphFile(argv[2]);
    int s = 0;
    bool trace = false, stats = false;
    for (int i = 3; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--trace") trace = true;
        else if (a == "--stats") stats = true;
        else s = std::stoi(a);
    }
    std::ostream* tr = trace ? &std::cout : nullptr;
    Stats st;
    if (algo == "dijkstra_array") printSSSP(g, dijkstraArray<true>(g, s, &st, tr), s);
    else if (algo == "dijkstra_heap") printSSSP(g, dijkstraHeap<true>(g, s, &st, tr), s);
    else if (algo == "bellman_ford") printSSSP(g, bellmanFord<true>(g, s, &st, tr), s);
    else if (algo == "floyd_warshall") printAPSP(floydWarshall<true>(g, &st, tr), true);
    else if (algo == "n_dijkstra_heap") printAPSP(repeatedDijkstra<true>(g, DijkstraKind::Heap, &st), false);
    else { std::cerr << "Giai thuat khong hop le\n"; return 1; }
    if (stats)
        std::cout << "So phep toan: ops=" << st.ops() << " (xet canh=" << st.relax << ", so sanh min/heap="
                  << st.heapCmp << "), noi long thanh cong=" << st.updates << ", so luot=" << st.passes << '\n';
    return 0;
}
