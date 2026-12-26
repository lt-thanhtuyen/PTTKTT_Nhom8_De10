// anomaly_check.cpp — Kiểm chứng giả thuyết cho điểm bất thường trên đồ thị quét mật độ:
// tại mật độ 1,0 thời gian n×Dijkstra GIẢM so với mật độ 0,7 dù số phép toán TĂNG.
// Giả thuyết: ở mật độ 1, danh sách kề của mỗi đỉnh là đúng 0,1,...,n-1 theo thứ tự tăng
// => truy cập dist[v], done[v] tuần tự, nhánh `!done[v] && ...` dễ đoán.
// Thí nghiệm: giữ nguyên đồ thị, chỉ XÁO TRỘN thứ tự trong mỗi danh sách kề rồi đo lại.
// Dùng: ./bin/anomaly_check tests/bench/density/dense_n400_p1.00_s1.txt tests/bench/density/dense_n400_p0.70_s1.txt
#include <algorithm>
#include <chrono>
#include <iostream>

#include "apsp.hpp"
#include "generator.hpp"

using namespace sp;

static double timeIt(const Graph& g) {
    double best = 1e18;
    for (int r = 0; r < 5; ++r) {
        auto t0 = std::chrono::steady_clock::now();
        APSPResult res = repeatedDijkstra<false>(g, DijkstraKind::Heap);
        auto t1 = std::chrono::steady_clock::now();
        if (res.dist.empty()) return -1;
        best = std::min(best, std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    return best;
}

int main(int argc, char** argv) {
    for (int a = 1; a < argc; ++a) {
        Graph g = readGraphFile(argv[a]);
        double sorted = timeIt(g);
        Rng rng(7);
        for (auto& lst : g.adj)
            for (size_t i = lst.size(); i > 1; --i) std::swap(lst[i - 1], lst[rng.uniform(0, static_cast<long long>(i) - 1)]);
        double shuffled = timeIt(g);
        std::cout << argv[a] << "\n  ke theo thu tu tang: " << sorted << " ms   ke xao tron: " << shuffled << " ms\n";
    }
}
