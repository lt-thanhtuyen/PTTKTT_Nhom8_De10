// CSES 1671 — Shortest Routes I (phụ trách: Trí) — Dijkstra heap
// Đề: n <= 1e5 thành phố, m <= 2e5 chuyến bay MỘT CHIỀU, trọng số <= 1e9.
// In khoảng cách ngắn nhất từ thành phố 1 tới mọi thành phố (đảm bảo tới được).
// Chú ý: tổng có thể tới ~1e14 => phải dùng long long.
// Độ phức tạp: O((n + m) log n).
#include <algorithm>
#include <array>
#include <climits>
#include <iostream>
#include <queue>
#include <vector>
using namespace std;
using ll = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, m;
    cin >> n >> m;
    vector<vector<pair<int, ll>>> adj(n + 1);
    for (int i = 0; i < m; ++i) {
        int a, b; ll c;
        cin >> a >> b >> c;
        adj[a].push_back({b, c});
    }
    const ll INF = LLONG_MAX / 4;
    vector<ll> dist(n + 1, INF);
    priority_queue<pair<ll, int>, vector<pair<ll, int>>, greater<>> pq;
    dist[1] = 0;
    pq.push({0, 1});
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > dist[u]) continue;
        for (auto [v, w] : adj[u])
            if (d + w < dist[v]) { dist[v] = d + w; pq.push({dist[v], v}); }
    }
    for (int v = 1; v <= n; ++v) cout << dist[v] << (v == n ? '\n' : ' ');
}
