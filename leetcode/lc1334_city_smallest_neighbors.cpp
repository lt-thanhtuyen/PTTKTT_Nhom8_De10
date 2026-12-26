// LeetCode 1334 — Find the City With the Smallest Number of Neighbors at a
// Threshold Distance (phụ trách: Tuyền) — Floyd–Warshall
// Đề: đồ thị VÔ HƯỚNG n thành phố; với mỗi thành phố đếm số thành phố khác có
// khoảng cách ngắn nhất <= distanceThreshold. Trả về thành phố có số đếm NHỎ NHẤT,
// hòa thì lấy chỉ số LỚN NHẤT.
// Lời giải: Floyd–Warshall (n <= 100 nên n³ = 10^6), mỗi cạnh vô hướng = 2 cạnh có hướng.
// Độ phức tạp: Θ(n³) thời gian, Θ(n²) bộ nhớ.
#include <algorithm>
#include <array>
#include <climits>
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

class Solution {
public:
    int findTheCity(int n, vector<vector<int>>& edges, int distanceThreshold) {
        const int INF = 1e9;  // đủ lớn, INF + INF vẫn không tràn int
        vector<vector<int>> d(n, vector<int>(n, INF));
        for (int i = 0; i < n; ++i) d[i][i] = 0;
        for (auto& e : edges) {
            d[e[0]][e[1]] = min(d[e[0]][e[1]], e[2]);
            d[e[1]][e[0]] = min(d[e[1]][e[0]], e[2]);
        }
        for (int k = 0; k < n; ++k)              // k NGOÀI CÙNG
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < n; ++j)
                    if (d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
        int best = -1, bestCnt = INT_MAX;
        for (int i = 0; i < n; ++i) {
            int cnt = 0;
            for (int j = 0; j < n; ++j) cnt += (i != j && d[i][j] <= distanceThreshold);
            if (cnt <= bestCnt) { bestCnt = cnt; best = i; }   // "<=" => hòa lấy chỉ số lớn
        }
        return best;
    }
};

// Đầu vào: n threshold m, rồi m dòng u v w.
int main() {
    int n, th, m;
    while (cin >> n >> th >> m) {
        vector<vector<int>> e(m, vector<int>(3));
        for (auto& x : e) cin >> x[0] >> x[1] >> x[2];
        cout << Solution().findTheCity(n, e, th) << '\n';
    }
}
