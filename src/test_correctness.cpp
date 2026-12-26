// test_correctness.cpp — Bộ kiểm thử TÍNH ĐÚNG.
//   1. Test nhỏ có đáp án đã biết (tests/small, sinh từ small_cases.hpp).
//   2. Kiểm tra truy vết: tổng trọng số trên đường đi == dist.
//   3. So khớp chéo giữa các giải thuật trên hàng nghìn đồ thị NGẪU NHIÊN
//      (kể cả oracle vét cạn) theo từng điều kiện: không âm / âm hợp lệ / có chu trình âm.
//   4. Kiểm thử heap có chỉ mục và tính tái tạo của bộ sinh dữ liệu.
// Chạy: ./bin/test_correctness [thu_muc_tests]   — trả mã 0 nếu mọi test đều qua.
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "apsp.hpp"
#include "bellman_ford.hpp"
#include "brute_force.hpp"
#include "dijkstra.hpp"
#include "experiments.hpp"
#include "floyd_warshall.hpp"
#include "small_cases.hpp"

using namespace sp;
namespace fs = std::filesystem;

static int passed = 0, failed = 0;

static void check(bool ok, const std::string &what)
{
    if (ok)
    {
        ++passed;
        return;
    }
    ++failed;
    if (failed <= 30)
        std::cout << "  [FAIL] " << what << '\n';
}

static std::string vecStr(const std::vector<Weight> &v)
{
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i)
        s += (i ? " " : "") + fmtDist(v[i]);
    return s + "]";
}

static std::vector<Weight> row(const APSPResult &r, int s)
{
    return std::vector<Weight>(r.dist.begin() + static_cast<size_t>(s) * r.n,
                               r.dist.begin() + static_cast<size_t>(s + 1) * r.n);
}

// Trọng số nhỏ nhất của cạnh u->v (xử lý cạnh song song); INF nếu không có.
static Weight minEdge(const Graph &g, int u, int v)
{
    Weight b = INF;
    for (const auto &[x, w] : g.adj[u])
        if (x == v)
            b = std::min(b, w);
    return b;
}

// Đường đi truy vết từ parent phải bắt đầu ở s, đi theo cạnh có thật và có tổng = dist.
static bool pathsValid(const Graph &g, const SSSPResult &r, int s)
{
    for (int t = 0; t < g.n; ++t)
    {
        if (r.dist[t] >= INF || r.dist[t] <= NEG_INF)
            continue;
        std::vector<int> p = buildPath(r, s, t);
        if (p.empty() || p.front() != s || p.back() != t)
            return false;
        Weight sum = 0;
        for (size_t i = 0; i + 1 < p.size(); ++i)
        {
            Weight w = minEdge(g, p[i], p[i + 1]);
            if (w == INF)
                return false;
            sum += w;
        }
        if (sum != r.dist[t])
            return false;
    }
    return true;
}

static bool floydPathsValid(const Graph &g, const APSPResult &r)
{
    for (int i = 0; i < g.n; ++i)
        for (int j = 0; j < g.n; ++j)
        {
            Weight d = r.at(i, j);
            if (d >= INF || d <= NEG_INF)
                continue;
            std::vector<int> p = floydPath(r, i, j);
            if (p.empty() || p.front() != i || p.back() != j)
                return false;
            Weight sum = 0;
            for (size_t k = 0; k + 1 < p.size(); ++k)
            {
                Weight w = minEdge(g, p[k], p[k + 1]);
                if (w == INF)
                    return false;
                sum += w;
            }
            if (sum != d)
                return false;
        }
    return true;
}

// ---------------------------------------------------------------- 1. test nhỏ
static std::vector<Weight> parseRow(std::istream &in, int n)
{
    std::vector<Weight> v(n);
    for (int i = 0; i < n; ++i)
    {
        std::string t;
        in >> t;
        v[i] = (t == "INF") ? INF : (t == "-INF") ? NEG_INF
                                                  : std::stoll(t);
    }
    return v;
}

static void testSmallCases(const fs::path &dir)
{
    std::cout << "== 1. Test nho co dap an (" << dir << ")\n";
    for (const SmallCase &c : smallCases())
    {
        // Đọc từ TỆP đã sinh (kiểm cả đường đọc/ghi), fallback sang dữ liệu trong mã.
        Graph g = fs::exists(dir / (c.name + ".txt")) ? readGraphFile((dir / (c.name + ".txt")).string()) : c.graph();
        std::vector<Weight> exp = c.expectSSSP;
        std::vector<std::vector<Weight>> expA = c.expectAPSP;
        if (fs::exists(dir / (c.name + ".ans")))
        {
            std::ifstream a(dir / (c.name + ".ans"));
            std::string tag;
            int src;
            a >> tag >> src;
            exp = parseRow(a, g.n);
            if (a >> tag && tag == "APSP")
            {
                expA.clear();
                for (int i = 0; i < g.n; ++i)
                    expA.push_back(parseRow(a, g.n));
            }
        }
        const int s = c.source;
        SSSPResult bf = bellmanFord(g, s);
        check(bf.dist == exp, c.name + ": Bellman-Ford " + vecStr(bf.dist) + " != " + vecStr(exp));
        check(pathsValid(g, bf, s), c.name + ": truy vet Bellman-Ford");
        APSPResult fw = floydWarshall(g);
        check(row(fw, s) == exp, c.name + ": Floyd hang nguon " + vecStr(row(fw, s)));
        check(floydPathsValid(g, fw), c.name + ": truy vet Floyd");
        for (size_t i = 0; i < expA.size(); ++i)
            check(row(fw, static_cast<int>(i)) == expA[i], c.name + ": Floyd hang " + std::to_string(i));

        SSSPResult da = dijkstraArray(g, s), dh = dijkstraHeap(g, s);
        if (c.dijkstraValid)
        {
            check(da.dist == exp, c.name + ": Dijkstra mang " + vecStr(da.dist));
            check(dh.dist == exp, c.name + ": Dijkstra heap " + vecStr(dh.dist));
            check(pathsValid(g, da, s) && pathsValid(g, dh, s), c.name + ": truy vet Dijkstra");
            APSPResult nd = repeatedDijkstra(g, DijkstraKind::Heap);
            for (size_t i = 0; i < expA.size(); ++i)
                check(row(nd, static_cast<int>(i)) == expA[i], c.name + ": n x Dijkstra");
        }
        if (c.name == "ex2_counter")
        {
            // Phản ví dụ: Dijkstra PHẢI cho kết quả sai ở đây.
            check(da.dist != exp && dh.dist != exp, "ex2: Dijkstra le ra phai sai voi canh am");
            std::cout << "  ex2 (phan vi du): dung = " << vecStr(exp) << ", Dijkstra = " << vecStr(da.dist) << '\n';
        }
        if (!bf.negCycle)
        {
            check(bruteForceSSSP(g, s) == exp, c.name + ": vet can");
        }
    }
}

// ---------------------------------------------------------------- 3. ngẫu nhiên
static void testRandom()
{
    std::cout << "== 3. So khop cheo tren do thi ngau nhien\n";
    Rng rng(20251225);

    // (a) Trọng số KHÔNG ÂM (có cả cạnh 0): mọi giải thuật phải trùng nhau và trùng vét cạn.
    for (int it = 0; it < 400; ++it)
    {
        int n = static_cast<int>(rng.uniform(1, 8));
        Graph g = genSmallRandom(n, 0.1 + 0.6 * rng.real01(), 0, 20, rng);
        APSPResult fw = floydWarshall(g), nda = repeatedDijkstra(g, DijkstraKind::Array),
                   ndh = repeatedDijkstra(g, DijkstraKind::Heap);
        check(fw.dist == nda.dist && fw.dist == ndh.dist, "(a) APSP khong khop, it=" + std::to_string(it));
        for (int s = 0; s < n; ++s)
        {
            SSSPResult da = dijkstraArray(g, s), dh = dijkstraHeap(g, s), bf = bellmanFord(g, s);
            std::vector<Weight> br = bruteForceSSSP(g, s);
            check(da.dist == br && dh.dist == br && bf.dist == br && row(fw, s) == br,
                  "(a) SSSP khong khop vet can, it=" + std::to_string(it));
            check(pathsValid(g, da, s) && pathsValid(g, dh, s) && pathsValid(g, bf, s), "(a) truy vet");
        }
        check(floydPathsValid(g, fw), "(a) truy vet Floyd");
    }
    // (b) Cạnh âm nhưng KHÔNG có chu trình âm (đổi trọng số bằng thế).
    for (int it = 0; it < 400; ++it)
    {
        int n = static_cast<int>(rng.uniform(1, 8));
        Graph g = genSmallRandom(n, 0.1 + 0.6 * rng.real01(), 0, 20, rng);
        applyPotential(g, rng.next(), 15);
        APSPResult fw = floydWarshall(g);
        check(!fw.negCycle, "(b) Floyd co chu trinh am");
        for (int s = 0; s < n; ++s)
        {
            SSSPResult bf = bellmanFord(g, s);
            std::vector<Weight> br = bruteForceSSSP(g, s);
            check(!bf.negCycle && bf.dist == br && row(fw, s) == br, "(b) BF/Floyd != vet can");
            check(pathsValid(g, bf, s), "(b) truy vet BF");
        }
    }
    // (c) Trọng số tùy ý, CÓ THỂ có chu trình âm: Bellman–Ford từng nguồn == hàng Floyd
    //     (kể cả các giá trị −∞ và +∞).
    int withNeg = 0;
    for (int it = 0; it < 1500; ++it)
    {
        int n = static_cast<int>(rng.uniform(1, 8));
        Graph g = genSmallRandom(n, 0.1 + 0.5 * rng.real01(), -6, 15, rng);
        APSPResult fw = floydWarshall(g);
        withNeg += fw.negCycle;
        for (int s = 0; s < n; ++s)
        {
            SSSPResult bf = bellmanFord(g, s);
            check(bf.dist == row(fw, s), "(c) BF " + vecStr(bf.dist) + " != Floyd " + vecStr(row(fw, s)));
            if (!bf.negCycle)
                check(bf.dist == bruteForceSSSP(g, s), "(c) BF != vet can");
        }
    }
    std::cout << "  (c) so do thi co chu trinh am: " << withNeg << "/1500\n";
    // (d) Đồ thị VỪA (n 50..200) sinh bằng chính bộ sinh benchmark.
    for (int it = 0; it < 30; ++it)
    {
        int n = static_cast<int>(rng.uniform(50, 200));
        Graph g = (it % 2) ? genSparse(n, 5LL * n, rng.next()) : genDensity(n, 0.3, rng.next());
        APSPResult fw = floydWarshall(g), ndh = repeatedDijkstra(g, DijkstraKind::Heap);
        check(fw.dist == ndh.dist, "(d) Floyd != n x Dijkstra heap");
        for (int s : {0, n / 2, n - 1})
        {
            SSSPResult da = dijkstraArray(g, s), dh = dijkstraHeap(g, s), bf = bellmanFord(g, s);
            check(da.dist == dh.dist && dh.dist == bf.dist && bf.dist == row(fw, s), "(d) SSSP vua");
        }
        applyPotential(g, rng.next());
        APSPResult fw2 = floydWarshall(g);
        check(bellmanFord(g, 0).dist == row(fw2, 0), "(d) BF != Floyd (canh am)");
    }
    // (e) Trường hợp đặc biệt của bộ sinh: chuỗi và DAG xấu nhất.
    for (int n : {2, 3, 10, 57})
    {
        Graph c1 = genChain(n, true, 7), c2 = genChain(n, false, 7);
        check(bellmanFord(c1, 0).dist == bellmanFord(c2, 0).dist, "(e) chuoi xuoi/nguoc");
        Graph dw = genDijkstraWorst(n, 9);
        Stats st;
        SSSPResult r = dijkstraHeap<true>(dw, 0, &st);
        check(r.dist == dijkstraArray(dw, 0).dist, "(e) DAG xau nhat");
        check(st.updates == static_cast<std::uint64_t>(n) * (n - 1) / 2, "(e) DAG: so lan giam khoa = n(n-1)/2");
    }
}

// ---------------------------------------------------------------- 4. heap + sinh dữ liệu
static void testHeapAndGenerator(const fs::path &testsDir)
{
    std::cout << "== 4. Heap co chi muc & tai tao bo sinh\n";
    Rng rng(42);
    for (int it = 0; it < 200; ++it)
    {
        int n = static_cast<int>(rng.uniform(1, 60));
        IndexedMinHeap<false> h(n);
        std::map<int, Weight> ref; // tập tham chiếu
        for (int op = 0; op < 300; ++op)
        {
            int v = static_cast<int>(rng.uniform(0, n - 1));
            long long kind = rng.uniform(0, 2);
            if (kind < 2)
            {
                Weight k = rng.uniform(0, 1000);
                if (!h.contains(v))
                {
                    h.push(v, k);
                    ref[v] = k;
                }
                else if (k < ref[v])
                {
                    h.decreaseKey(v, k);
                    ref[v] = k;
                }
            }
            else if (!h.empty())
            {
                Weight best = INF;
                for (auto &[x, k] : ref)
                    best = std::min(best, k);
                int got = h.popMin();
                check(ref.count(got) && ref[got] == best, "heap popMin sai");
                ref.erase(got);
            }
            check(h.empty() == ref.empty(), "heap empty sai");
        }
    }
    // Cùng seed -> cùng đồ thị; tệp trong tests/bench (nếu đã sinh) khớp với bộ sinh.
    int compared = 0;
    for (const Dataset &ds : allDatasets())
    {
        if (ds.n > 300 || ds.group == "density")
            continue;
        Graph a = ds.generate(), b = ds.generate();
        bool same = a.n == b.n && a.m() == b.m();
        for (size_t i = 0; same && i < a.edges.size(); ++i)
            same = a.edges[i].u == b.edges[i].u && a.edges[i].v == b.edges[i].v && a.edges[i].w == b.edges[i].w;
        check(same, "bo sinh khong tai tao: " + ds.file());
        fs::path f = testsDir / "bench" / ds.file();
        if (fs::exists(f))
        {
            Graph c = readGraphFile(f.string());
            bool eq = c.n == a.n && c.m() == a.m();
            for (size_t i = 0; eq && i < a.edges.size(); ++i)
                eq = c.edges[i].u == a.edges[i].u && c.edges[i].v == a.edges[i].v && c.edges[i].w == a.edges[i].w;
            check(eq, "tep khong khop bo sinh: " + f.string());
            ++compared;
        }
    }
    std::cout << "  so tep benchmark da doi chieu voi bo sinh: " << compared << '\n';
}

int main(int argc, char **argv)
{
    fs::path tests = argc > 1 ? argv[1] : "tests";
    testSmallCases(tests / "small");
    std::cout << "== 2. Truy vet duoc kiem trong cac muc 1 va 3\n";
    testRandom();
    testHeapAndGenerator(tests);
    std::cout << "\nKET QUA: " << passed << " dat, " << failed << " truot\n";
    return failed == 0 ? 0 : 1;
}
