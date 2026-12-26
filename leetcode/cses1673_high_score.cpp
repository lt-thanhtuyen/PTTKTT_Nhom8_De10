// CSES 1673 — High Score (phụ trách: Hùng) — Bellman–Ford + phát hiện chu trình
// Đề: n <= 2500 phòng, m <= 5000 đường hầm MỘT CHIỀU có điểm x (có thể âm). Đi từ 1
// tới n, tối đa hóa tổng điểm; nếu điểm có thể lớn tùy ý thì in -1.
// Lời giải: đổi dấu trọng số (w = -x) => bài toán đường đi NGẮN NHẤT; "lớn tùy ý"
// tương đương có chu trình ÂM vừa tới được từ 1 vừa đi tới được n.
//   1. Bellman–Ford n-1 lượt từ 1.
//   2. Lượt thứ n: đỉnh v còn nới lỏng được => v bị ảnh hưởng bởi chu trình âm.
//      Lan ảnh hưởng theo cạnh ra (BFS). Nếu n bị ảnh hưởng => -1.
// Độ phức tạp: O(n·m) ≈ 1.25e7.
#include <algorithm>
#include <array>
#include <climits>
#include <iostream>
#include <queue>
#include <vector>
using namespace std;
using ll = long long;

int main() {
    int n, m;
    cin >> n >> m;
    vector<array<ll, 3>> e(m);
    vector<vector<int>> adj(n + 1);
    for (auto& [a, b, x] : e) { cin >> a >> b >> x; x = -x; adj[a].push_back(b); }
    const ll INF = LLONG_MAX / 4;
    vector<ll> dist(n + 1, INF);
    dist[1] = 0;
    for (int it = 1; it <= n - 1; ++it) {
        bool changed = false;
        for (auto& [a, b, w] : e)
            if (dist[a] != INF && dist[a] + w < dist[b]) { dist[b] = dist[a] + w; changed = true; }
        if (!changed) break;                       // dừng sớm
    }
    vector<char> bad(n + 1, 0);
    queue<int> q;
    for (auto& [a, b, w] : e)
        if (dist[a] != INF && dist[a] + w < dist[b] && !bad[b]) { bad[b] = 1; q.push(b); }
    while (!q.empty()) {                           // lan "−∞" theo cạnh ra
        int u = q.front(); q.pop();
        for (int v : adj[u]) if (!bad[v]) { bad[v] = 1; q.push(v); }
    }
    if (bad[n]) cout << -1 << '\n';
    else cout << -dist[n] << '\n';
}
