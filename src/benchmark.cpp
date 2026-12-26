// benchmark.cpp — Đo THỜI GIAN và SỐ PHÉP TOÁN của mọi giải thuật trên bộ test.
// Với mỗi (tệp, giải thuật):
//   * 1 lần chạy ở chế độ ĐẾM (COUNT=true) để lấy số phép toán (tất định) — lần này
//     cũng đóng vai trò "khởi động" (làm nóng bộ nhớ đệm);
//   * `reps` lần chạy ĐO GIỜ (COUNT=false), mỗi lần ghi một dòng CSV số liệu thô.
// Thời gian KHÔNG gồm đọc tệp; gồm cấp phát + khởi tạo kết quả của giải thuật.
// Kết quả các giải thuật trên cùng một tệp được so khớp bằng checksum (phát hiện sai).
//
// Dùng: ./bin/benchmark [--tests tests] [--out results/raw.csv] [--reps 5]
//                       [--group <ten>] [--maxn <N>]
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "apsp.hpp"
#include "bellman_ford.hpp"
#include "dijkstra.hpp"
#include "experiments.hpp"
#include "floyd_warshall.hpp"

using namespace sp;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

// Checksum của vector khoảng cách: tổng các giá trị hữu hạn + mã hóa số INF/−INF.
static std::uint64_t checksum(const std::vector<Weight>& d) {
    std::uint64_t h = 0;
    for (Weight x : d) {
        if (x >= INF) h = h * 31 + 1;
        else if (x <= NEG_INF) h = h * 31 + 2;
        else h = h * 31 + static_cast<std::uint64_t>(x) + 3;
    }
    return h;
}

struct Algo {
    std::string name;
    bool apsp;
    // chạy 1 lần; nếu st != nullptr thì chạy bản đếm. Trả về checksum.
    std::function<std::uint64_t(const Graph&, Stats*)> run;
};

static std::vector<Algo> makeAlgos() {
    return {
        {"dijkstra_array", false, [](const Graph& g, Stats* st) {
             return checksum(st ? dijkstraArray<true>(g, 0, st).dist : dijkstraArray<false>(g, 0).dist); }},
        {"dijkstra_heap", false, [](const Graph& g, Stats* st) {
             return checksum(st ? dijkstraHeap<true>(g, 0, st).dist : dijkstraHeap<false>(g, 0).dist); }},
        {"bellman_ford", false, [](const Graph& g, Stats* st) {
             return checksum(st ? bellmanFord<true>(g, 0, st).dist : bellmanFord<false>(g, 0).dist); }},
        {"floyd_warshall", true, [](const Graph& g, Stats* st) {
             return checksum(st ? floydWarshall<true>(g, st).dist : floydWarshall<false>(g).dist); }},
        {"n_dijkstra_array", true, [](const Graph& g, Stats* st) {
             return checksum(st ? repeatedDijkstra<true>(g, DijkstraKind::Array, st).dist
                                : repeatedDijkstra<false>(g, DijkstraKind::Array).dist); }},
        {"n_dijkstra_heap", true, [](const Graph& g, Stats* st) {
             return checksum(st ? repeatedDijkstra<true>(g, DijkstraKind::Heap, st).dist
                                : repeatedDijkstra<false>(g, DijkstraKind::Heap).dist); }},
    };
}

// Nhóm dữ liệu -> các giải thuật được đo trên nhóm đó.
static const std::map<std::string, std::vector<std::string>> PLAN = {
    {"sparse_large", {"dijkstra_array", "dijkstra_heap", "bellman_ford"}},
    {"dense", {"dijkstra_array", "dijkstra_heap", "bellman_ford",
               "floyd_warshall", "n_dijkstra_array", "n_dijkstra_heap"}},
    {"sparse_small", {"floyd_warshall", "n_dijkstra_array", "n_dijkstra_heap"}},
    {"chain", {"bellman_ford"}},
    {"dij_worst", {"dijkstra_array", "dijkstra_heap"}},
    {"density", {"floyd_warshall", "n_dijkstra_array", "n_dijkstra_heap"}},
};

int main(int argc, char** argv) {
    fs::path tests = "tests";
    std::string out = "results/raw.csv", onlyGroup;
    int reps = 5, maxn = 1 << 30;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() { return std::string(argv[++i]); };
        if (a == "--tests") tests = next();
        else if (a == "--out") out = next();
        else if (a == "--reps") reps = std::stoi(next());
        else if (a == "--group") onlyGroup = next();
        else if (a == "--maxn") maxn = std::stoi(next());
    }
    std::vector<Algo> algos = makeAlgos();
    fs::create_directories(fs::path(out).parent_path());
    std::ofstream csv(out);
    csv << "group,type,n,m,p,set,algorithm,kind,rep,time_ms,ops,relax,updates,heap_cmp,passes,checksum\n";

    int fileNo = 0, mismatches = 0;
    const auto all = allDatasets();
    for (const Dataset& ds : all) {
        ++fileNo;
        if (!onlyGroup.empty() && ds.group != onlyGroup) continue;
        if (ds.n > maxn) continue;
        fs::path path = tests / "bench" / ds.file();
        if (!fs::exists(path)) { std::cerr << "Thieu tep " << path << " (chay gen_data truoc)\n"; return 1; }
        Graph g = readGraphFile(path.string());
        std::cerr << "[" << fileNo << "/" << all.size() << "] " << ds.file() << " (m=" << g.m() << ")\n";

        std::map<bool, std::uint64_t> refSum;  // checksum tham chiếu cho SSSP / APSP
        for (const std::string& name : PLAN.at(ds.group)) {
            const Algo& al = *std::find_if(algos.begin(), algos.end(), [&](const Algo& x) { return x.name == name; });
            Stats st;
            std::uint64_t sum = al.run(g, &st);           // lần đếm phép toán (+ khởi động)
            if (!refSum.count(al.apsp)) refSum[al.apsp] = sum;
            else if (refSum[al.apsp] != sum) {
                ++mismatches;
                std::cerr << "  !! KHONG KHOP ket qua: " << name << " tren " << ds.file() << '\n';
            }
            for (int rep = 1; rep <= reps; ++rep) {
                auto t0 = Clock::now();
                std::uint64_t s2 = al.run(g, nullptr);
                auto t1 = Clock::now();
                double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
                if (s2 != sum) ++mismatches;
                char pbuf[32];
                std::snprintf(pbuf, sizeof pbuf, "%.2f", ds.p);
                csv << ds.group << ',' << ds.type << ',' << g.n << ',' << g.m() << ',' << pbuf << ','
                    << ds.set << ',' << name << ',' << (al.apsp ? "apsp" : "sssp") << ',' << rep << ','
                    << ms << ',' << st.ops() << ',' << st.relax << ',' << st.updates << ','
                    << st.heapCmp << ',' << st.passes << ',' << sum << '\n';
            }
        }
        csv.flush();
    }
    std::cerr << "Xong. So lan ket qua khong khop: " << mismatches << '\n';
    return mismatches == 0 ? 0 : 2;
}
