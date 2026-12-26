// CSES 1672 — Shortest Routes II (phụ trách: Tuyền) — Floyd–Warshall
// Đề: n <= 500 thành phố, m <= n² đường HAI CHIỀU (có thể song song), q <= 1e5 truy vấn
// "khoảng cách ngắn nhất a -> b", in -1 nếu không tới được.
// Vì n nhỏ, q lớn => tính sẵn mọi cặp bằng Floyd–Warshall Θ(n³) ≈ 1.25e8, trả lời O(1).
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
    int n, m, q;
    cin >> n >> m >> q;
    const ll INF = LLONG_MAX / 4;
    vector<vector<ll>> d(n + 1, vector<ll>(n + 1, INF));
    for (int i = 1; i <= n; ++i) d[i][i] = 0;
    for (int i = 0; i < m; ++i) {
        int a, b; ll c;
        cin >> a >> b >> c;
        if (c < d[a][b]) d[a][b] = d[b][a] = c;   // cạnh song song: lấy min
    }
    for (int k = 1; k <= n; ++k)
        for (int i = 1; i <= n; ++i) {
            if (d[i][k] == INF) continue;          // bỏ qua INF: nhanh hơn và không tràn số
            for (int j = 1; j <= n; ++j)
                if (d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
        }
    while (q--) {
        int a, b;
        cin >> a >> b;
        cout << (d[a][b] == INF ? -1 : d[a][b]) << '\n';
    }
}
