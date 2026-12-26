// small_cases.hpp — Bộ test NHỎ có ĐÁP ÁN ĐÃ BIẾT (tính tay, có trong báo cáo).
// gen_data ghi chúng ra tests/small/*.txt + *.ans; test_correctness kiểm lại.
#pragma once
#include <string>
#include <vector>

#include "graph.hpp"

namespace sp {

struct SmallCase {
    std::string name;
    std::string note;
    int n;
    std::vector<Edge> edges;
    int source;                              // nguồn cho bài một nguồn
    std::vector<Weight> expectSSSP;          // đáp án từ nguồn
    std::vector<std::vector<Weight>> expectAPSP;  // rỗng nếu không kiểm mọi cặp
    bool dijkstraValid;                      // mọi trọng số >= 0 ?
    Graph graph() const { Graph g(n); for (const Edge& e : edges) g.addEdge(e.u, e.v, e.w); return g; }
};

inline std::vector<SmallCase> smallCases() {
    const Weight I = INF, N = NEG_INF;
    std::vector<SmallCase> cs;
    // 1. Ví dụ chạy tay Dijkstra: có một lần giảm khóa (v1: 7 -> 5) và đỉnh 5 không tới được.
    cs.push_back({"ex1_dijkstra", "chay tay Dijkstra: giam khoa v1, v5 khong toi duoc", 6,
                  {{0, 1, 7}, {0, 2, 3}, {2, 1, 2}, {1, 3, 2}, {2, 3, 8}, {3, 4, 1}, {2, 4, 9}},
                  0, {0, 5, 3, 7, 8, I}, {}, true});
    // 2. Phản ví dụ: Dijkstra SAI khi có cạnh âm (2 -> 1 trọng số -2).
    cs.push_back({"ex2_counter", "phan vi du canh am: Dijkstra cho dist[1]=2, dist[3]=3 (sai)", 4,
                  {{0, 1, 2}, {0, 2, 3}, {2, 1, -2}, {1, 3, 1}},
                  0, {0, 1, 3, 2}, {}, false});
    // 3. Bellman–Ford có cạnh âm, không có chu trình âm (ví dụ CLRS Hình 24.4).
    cs.push_back({"ex3_bellman", "Bellman-Ford canh am hop le (s,t,x,y,z = 0..4)", 5,
                  {{0, 1, 6}, {0, 3, 7}, {1, 2, 5}, {1, 3, 8}, {1, 4, -4},
                   {2, 1, -2}, {3, 2, -3}, {3, 4, 9}, {4, 0, 2}, {4, 2, 7}},
                  0, {0, 2, 4, 7, -2}, {}, false});
    // 4. Chu trình âm TỚI ĐƯỢC (1->2->3->1, tổng -1) lan -INF sang 4;
    //    chu trình âm KHÔNG tới được (5<->6) => 5,6 vẫn là INF; 7 hữu hạn.
    cs.push_back({"ex4_negcycle", "chu trinh am toi duoc va khong toi duoc", 8,
                  {{0, 1, 1}, {1, 2, -1}, {2, 3, -1}, {3, 1, 1}, {3, 4, 2}, {5, 6, -5}, {6, 5, 1}, {0, 7, 4}},
                  0, {0, N, N, N, N, I, I, 4}, {}, false});
    // 5. Ví dụ chạy tay Floyd–Warshall 4 đỉnh.
    cs.push_back({"ex5_floyd", "chay tay Floyd-Warshall 4 dinh", 4,
                  {{0, 1, 3}, {0, 3, 7}, {1, 0, 8}, {1, 2, 2}, {2, 0, 5}, {2, 3, 1}, {3, 0, 2}},
                  0, {0, 3, 5, 6},
                  {{0, 3, 5, 6}, {5, 0, 2, 3}, {3, 6, 0, 1}, {2, 5, 7, 0}}, true});
    // 6. Floyd–Warshall: đường chéo âm (chu trình 1<->2 tổng -1) => các cặp bị ảnh hưởng nhận -INF.
    cs.push_back({"ex6_floyd_neg", "Floyd: duong cheo am, cap bi anh huong", 4,
                  {{0, 1, 1}, {1, 2, -2}, {2, 1, 1}, {2, 3, 1}},
                  0, {0, N, N, N},
                  {{0, N, N, N}, {I, N, N, N}, {I, N, N, N}, {I, I, I, 0}}, false});
    // 7. Cạnh trọng số 0 và hòa (hai đường cùng độ dài tới 3).
    cs.push_back({"ex7_zero_tie", "canh 0 va hoa", 4,
                  {{0, 1, 0}, {0, 2, 1}, {1, 2, 1}, {2, 3, 0}, {1, 3, 1}},
                  0, {0, 0, 1, 1},
                  {{0, 0, 1, 1}, {I, 0, 1, 1}, {I, I, 0, 0}, {I, I, I, 0}}, true});
    // 8. Một đỉnh, không cạnh.
    cs.push_back({"ex8_single", "mot dinh", 1, {}, 0, {0}, {{0}}, true});
    // 9. Cạnh song song (lấy min) và khuyên dương.
    cs.push_back({"ex9_parallel", "canh song song va khuyen", 2,
                  {{0, 1, 5}, {0, 1, 3}, {1, 1, 2}}, 0, {0, 3}, {{0, 3}, {I, 0}}, true});
    return cs;
}

}  // namespace sp
