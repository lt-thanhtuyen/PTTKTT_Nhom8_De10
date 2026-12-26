// LeetCode 743 — Network Delay Time (phụ trách: Trí)  — Dijkstra heap
// Đề: n nút (1..n), times[i] = (u, v, w) là cạnh có hướng, tín hiệu phát từ k.
// Hỏi thời gian để MỌI nút nhận được tín hiệu, hoặc -1 nếu có nút không tới được.
// Lời giải: Dijkstra từ k (w >= 0), đáp án = max dist; nếu có dist = INF => -1.
// Độ phức tạp: O((n + m) log n) thời gian, O(n + m) bộ nhớ.
#include <algorithm>
#include <array>
#include <climits>
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

class Solution {
public:
    int networkDelayTime(vector<vector<int>>& times, int n, int k) {
        vector<vector<pair<int, int>>> adj(n + 1);
        for (auto& t : times) adj[t[0]].push_back({t[1], t[2]});
        const int INF = INT_MAX;
        vector<int> dist(n + 1, INF);
        // Heap "lười": cho phép bản sao, bỏ qua phần tử lỗi thời khi lấy ra.
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;
        dist[k] = 0;
        pq.push({0, k});
        while (!pq.empty()) {
            auto [d, u] = pq.top(); pq.pop();
            if (d > dist[u]) continue;          // bản sao cũ => bỏ qua
            for (auto [v, w] : adj[u])
                if (d + w < dist[v]) { dist[v] = d + w; pq.push({dist[v], v}); }
        }
        int ans = 0;
        for (int v = 1; v <= n; ++v) {
            if (dist[v] == INF) return -1;
            ans = max(ans, dist[v]);
        }
        return ans;
    }
};

// Chạy thử cục bộ. Đầu vào: n k m, rồi m dòng u v w.
int main() {
    int n, k, m;
    while (cin >> n >> k >> m) {
        vector<vector<int>> times(m, vector<int>(3));
        for (auto& t : times) cin >> t[0] >> t[1] >> t[2];
        cout << Solution().networkDelayTime(times, n, k) << '\n';
    }
}
