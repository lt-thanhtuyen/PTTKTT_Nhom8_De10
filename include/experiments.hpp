// experiments.hpp — KẾ HOẠCH THỰC NGHIỆM (nguồn sự thật duy nhất).
// gen_data dùng danh sách này để ghi tệp vào tests/bench/, benchmark dùng
// đúng danh sách này để đọc tệp và biết chạy giải thuật nào trên nhóm nào.
// Mỗi nhóm có >= 8 mức kích thước, mỗi mức 5 bộ dữ liệu (set = 1..5).
#pragma once
#include <cstdio>
#include <string>
#include <vector>

#include "generator.hpp"

namespace sp {

constexpr int SETS_PER_LEVEL = 5;

struct Dataset {
    std::string group;   // thư mục con trong tests/bench
    std::string type;    // sparse | dense | chain_worst | chain_best | dij_worst
    int n;
    long long m;         // số cạnh mục tiêu (sparse) hoặc 0
    double p;            // mật độ (dense) hoặc 0
    int set;             // 1..5
    std::string file() const {
        char buf[160];
        if (type == "sparse")
            std::snprintf(buf, sizeof buf, "%s_n%d_m%lld_s%d.txt", type.c_str(), n, m, set);
        else if (type == "dense")
            std::snprintf(buf, sizeof buf, "%s_n%d_p%.2f_s%d.txt", type.c_str(), n, p, set);
        else
            std::snprintf(buf, sizeof buf, "%s_n%d_s%d.txt", type.c_str(), n, set);
        return group + "/" + buf;
    }
    std::uint64_t seed() const { return seedFromName(file()); }
    Graph generate() const {
        if (type == "sparse") return genSparse(n, m, seed());
        if (type == "dense") return genDensity(n, p, seed());
        if (type == "chain_worst") return genChain(n, true, seed());
        if (type == "chain_best") return genChain(n, false, seed());
        return genDijkstraWorst(n, seed());
    }
};

inline std::vector<Dataset> allDatasets() {
    std::vector<Dataset> v;
    auto add = [&](const std::string& g, const std::string& t, int n, long long m, double p) {
        for (int s = 1; s <= SETS_PER_LEVEL; ++s) v.push_back({g, t, n, m, p, s});
    };
    // Một nguồn trên đồ thị THƯA lớn (m = 5n): Dijkstra mảng/heap, Bellman–Ford.
    for (int n : {250, 500, 1000, 2000, 4000, 8000, 16000, 32000}) add("sparse_large", "sparse", n, 5LL * n, 0);
    // Mọi cặp trên đồ thị THƯA nhỏ (m = 5n).
    for (int n : {100, 150, 200, 300, 400, 600, 800, 1000}) add("sparse_small", "sparse", n, 5LL * n, 0);
    // Đồ thị DÀY p = 0.5 (m ≈ n²/2): dùng cho cả một nguồn và mọi cặp.
    for (int n : {100, 150, 200, 300, 400, 600, 800, 1000}) add("dense", "dense", n, 0, 0.5);
    // Bellman–Ford: chuỗi xấu nhất / tốt nhất.
    for (int n : {125, 250, 500, 1000, 2000, 4000, 8000, 16000}) {
        add("chain", "chain_worst", n, 0, 0);
        add("chain", "chain_best", n, 0, 0);
    }
    // Dijkstra heap xấu nhất (DAG đầy đủ, m = n(n-1)/2 lần decrease-key).
    for (int n : {50, 100, 150, 200, 300, 400, 600, 800}) add("dij_worst", "dij_worst", n, 0, 0);
    // Quét mật độ để tìm ngưỡng Floyd–Warshall vs n lần Dijkstra.
    for (int n : {200, 300, 400})
        for (double p : {0.01, 0.02, 0.05, 0.10, 0.20, 0.30, 0.50, 0.70, 1.00}) add("density", "dense", n, 0, p);
    return v;
}

}  // namespace sp
