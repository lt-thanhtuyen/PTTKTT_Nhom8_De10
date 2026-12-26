// gen_data.cpp — Sinh TOÀN BỘ bộ test từ kế hoạch thực nghiệm (seed cố định).
// Cách dùng:  ./bin/gen_data [thu_muc_tests] [--group <ten_nhom>]
//   tests/small/  : test nhỏ có đáp án (.txt + .ans)
//   tests/bench/  : bộ benchmark, mỗi tệp ghi rõ loại, n, m, seed ở dòng '#'.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "experiments.hpp"
#include "small_cases.hpp"

namespace fs = std::filesystem;
using namespace sp;

static void writeSmall(const fs::path& dir) {
    fs::create_directories(dir);
    for (const SmallCase& c : smallCases()) {
        Graph g = c.graph();
        std::ofstream f(dir / (c.name + ".txt"));
        writeGraph(f, g, c.note);
        std::ofstream a(dir / (c.name + ".ans"));
        a << "SSSP " << c.source << '\n';
        for (Weight d : c.expectSSSP) a << fmtDist(d) << ' ';
        a << '\n';
        if (!c.expectAPSP.empty()) {
            a << "APSP\n";
            for (const auto& row : c.expectAPSP) {
                for (Weight d : row) a << fmtDist(d) << ' ';
                a << '\n';
            }
        }
    }
    std::cout << "Da ghi " << smallCases().size() << " test nho vao " << dir << '\n';
}

int main(int argc, char** argv) {
    fs::path root = "tests";
    std::string onlyGroup;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--group" && i + 1 < argc) onlyGroup = argv[++i];
        else root = a;
    }
    if (onlyGroup.empty()) writeSmall(root / "small");

    size_t count = 0;
    for (const Dataset& ds : allDatasets()) {
        if (!onlyGroup.empty() && ds.group != onlyGroup) continue;
        fs::path path = root / "bench" / ds.file();
        fs::create_directories(path.parent_path());
        Graph g = ds.generate();
        std::ofstream f(path);
        writeGraph(f, g, "group=" + ds.group + " type=" + ds.type + " n=" + std::to_string(g.n) +
                             " m=" + std::to_string(g.m()) + " set=" + std::to_string(ds.set) +
                             " seed=" + std::to_string(ds.seed()) + " source=0");
        if (++count % 50 == 0) std::cout << "  ... " << count << " tep\n";
    }
    std::cout << "Da sinh " << count << " tep benchmark vao " << (root / "bench") << '\n';
    return 0;
}
