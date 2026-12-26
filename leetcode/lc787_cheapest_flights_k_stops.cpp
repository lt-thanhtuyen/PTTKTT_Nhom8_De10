// LeetCode 787 — Cheapest Flights Within K Stops (phụ trách: Hùng) — Bellman–Ford theo LỚP
// Đề: tìm giá rẻ nhất từ src tới dst dùng TỐI ĐA k điểm dừng (tức <= k+1 chuyến bay).
// Lời giải: đúng công thức quy hoạch động của Bellman–Ford
//     d_i(v) = min(d_{i-1}(v), min_{(u,v)} d_{i-1}(u) + w)   với i = 1..k+1
// Điểm then chốt: mỗi lượt phải đọc từ BẢN SAO prev của lượt trước. Nếu nới lỏng
// tại chỗ (như Bellman–Ford thông thường) thì một lượt có thể đi được NHIỀU cạnh
// liền nhau => vượt quá giới hạn k điểm dừng => SAI. (Câu hỏi vấn đáp "cập nhật lớp".)
// Độ phức tạp: O((k+1)·m) thời gian, O(n) bộ nhớ.
#include <algorithm>
#include <array>
#include <climits>
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

class Solution {
public:
    int findCheapestPrice(int n, vector<vector<int>>& flights, int src, int dst, int k) {
        const int INF = INT_MAX;
        vector<int> dist(n, INF);
        dist[src] = 0;
        for (int i = 1; i <= k + 1; ++i) {
            vector<int> prev = dist;                 // ảnh chụp lớp i-1
            for (auto& f : flights) {
                int u = f[0], v = f[1], w = f[2];
                if (prev[u] != INF && prev[u] + w < dist[v]) dist[v] = prev[u] + w;
            }
        }
        return dist[dst] == INF ? -1 : dist[dst];
    }
};

// Đầu vào: n src dst k m, rồi m dòng u v w.
int main() {
    int n, src, dst, k, m;
    while (cin >> n >> src >> dst >> k >> m) {
        vector<vector<int>> f(m, vector<int>(3));
        for (auto& e : f) cin >> e[0] >> e[1] >> e[2];
        cout << Solution().findCheapestPrice(n, f, src, dst, k) << '\n';
    }
}
