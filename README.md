# Đề 10 — Đường đi ngắn nhất trên đồ thị có hướng có trọng số

Bài tập lớn môn **Phân tích thiết kế thuật toán**. Ngôn ngữ: **C++17** 

| Thành viên | Phụ trách | Chiến lược |
|---|---|---|
| Trí | Dijkstra (mảng O(n²) và heap nhị phân O((n+m) log n)), n lần Dijkstra | Tham lam |
| Hùng | Bellman–Ford có phát hiện chu trình âm | Quy hoạch động (theo số cạnh) |
| Tuyền | Floyd–Warshall, ngưỡng mật độ | Quy hoạch động (theo tập đỉnh trung gian) |
| Cả nhóm | Oracle vét cạn, bộ test, đo đạc | Biến đổi để trị · Vét cạn/quay lui |

## Môi trường thực nghiệm

Các số liệu trong `results/` và đồ thị trong `figures/` được đo với cấu hình sau:

| Thành phần | Cấu hình |
|---|---|
| Máy | Apple M1, RAM 8 GB |
| Hệ điều hành | macOS 26.6.2 (arm64) |
| Trình biên dịch | Apple clang version 21.0.0 (clang-2100.1.1.101) |
| Cờ biên dịch | `-std=c++17 -O2` |
| Python (vẽ đồ thị) | Python 3.11.15, matplotlib 3.11.2 |
| Đo đạc | Benchmark chạy đơn luồng; mỗi mức kích thước 5 bộ dữ liệu, mỗi bộ đo 5 lần |
| Ngôn ngữ | C++17 cho mọi giải thuật (so sánh công bằng), chỉ dùng thư viện chuẩn |

Chạy trên máy khác thì thời gian đo có thể khác; số phép toán và kết quả đường đi không đổi.

## Cấu trúc thư mục

```
include/            thư viện header-only
  graph.hpp         Graph, Edge, INF/NEG_INF, Stats (bộ đếm phép toán), đọc/ghi tệp
  indexed_heap.hpp  heap nhị phân có chỉ mục (decrease-key O(log n))
  dijkstra.hpp      dijkstraArray, dijkstraHeap
  bellman_ford.hpp  bellmanFord (dừng sớm + phát hiện & lan −∞)
  floyd_warshall.hpp floydWarshall (ma trận dist/next, đánh dấu −∞), floydPath
  apsp.hpp          repeatedDijkstra (n lần Dijkstra)
  brute_force.hpp   oracle vét cạn (quay lui mọi đường đơn) cho n ≤ 9
  generator.hpp     bộ sinh đồ thị có seed (SplitMix64, tái tạo trên mọi máy)
  experiments.hpp   KẾ HOẠCH THỰC NGHIỆM: danh sách mọi bộ test (dùng chung cho gen_data & benchmark)
  small_cases.hpp   test nhỏ có đáp án đã biết
src/
  sp_cli.cpp        chạy 1 giải thuật trên 1 tệp, có --trace (chạy tay) và --stats
  gen_data.cpp      sinh toàn bộ tests/
  test_correctness.cpp  bộ kiểm thử tính đúng
  benchmark.cpp     đo thời gian + số phép toán -> results/raw.csv
leetcode/           6 bài luyện tập (LC 743, 787, 1334; CSES 1671, 1672, 1673)
scripts/plot.py     tổng hợp CSV và vẽ mọi đồ thị (figures/)
scripts/check_leetcode.sh  chạy bài luyện tập trên ví dụ của đề
tests/small/        test nhỏ: *.txt (đồ thị) + *.ans (đáp án)
tests/bench/        375 tệp benchmark (sinh bằng script, KHÔNG nhập tay)
tests/CHECKSUMS.sha256  mã băm để kiểm tra bộ test sinh lại giống hệt
results/            raw.csv (số liệu thô mọi lần chạy, dùng để vẽ), raw_run1.csv (lần đo đầu, trước khi đo lại 2 nhóm bị nhiễu),
                    summary.csv, fit_table.csv, thresholds.csv, anomaly_check.txt, env.txt, benchmark.log
figures/            đồ thị PNG
report/             lưu vết từng bước chạy
```

## Cách chạy (macOS)

Yêu cầu: trình biên dịch C++17 (clang++ hoặc g++), Python 3 + matplotlib (chỉ để vẽ).

```bash
make clean && make        # biên dịch mọi chương trình vào bin/
./bin/gen_data tests      # sinh tests/small và tests/bench (seed cố định, ~4 giây, ~175 MB)
make verify-tests         # kiểm tra bộ test sinh lại khớp CHECKSUMS.sha256
make check                # bộ kiểm thử tính đúng (~100 000 phép kiểm)
make check-leetcode       # chạy 6 bài luyện tập trên ví dụ của đề
make bench                # đo đạc đầy đủ, ghi results/raw.csv
python3 -m venv .venv && .venv/bin/pip install matplotlib   # một lần
make plots                # vẽ lại toàn bộ figures/ từ results/raw.csv (+ sơ đồ ví dụ, lưu đồ)
```

Kiểm chứng điểm bất thường ở mật độ 1,0 (xem báo cáo mục 6.4): `./bin/anomaly_check tests/bench/density/dense_n400_p1.00_s1.txt tests/bench/density/dense_n400_p0.70_s1.txt`.

`tests/bench/` không đưa lên Git (~173 MB) — chạy `make tests` để sinh lại y hệt; bản ZIP nộp bài có đủ.

Chạy một giải thuật trên một tệp (dùng khi vấn đáp, chạy tay):

```bash
./bin/sp dijkstra_array tests/small/ex1_dijkstra.txt 0 --trace --stats
./bin/sp bellman_ford  tests/small/ex4_negcycle.txt 0 --trace
./bin/sp floyd_warshall tests/small/ex5_floyd.txt --trace
```

Giải thuật hợp lệ: `dijkstra_array`, `dijkstra_heap`, `bellman_ford`, `floyd_warshall`, `n_dijkstra_heap`.
Tự tạo đồ thị mới để chạy tay: viết tệp theo định dạng dưới đây rồi gọi `./bin/sp`.

## Định dạng tệp đồ thị

```
# dòng chú thích (tùy chọn): group=... type=... n=... m=... set=... seed=... source=0
n m
u v w        <- m dòng, cạnh có hướng u -> v trọng số w (số nguyên, có thể âm), 0 <= u,v < n
```

Tệp đáp án `tests/small/*.ans`:
```
SSSP <nguon>
d0 d1 ... d(n-1)       <- INF = không tới được, -INF = bị chu trình âm ảnh hưởng
APSP                   <- (nếu có) n dòng ma trận khoảng cách
```

Tên tệp benchmark ghi rõ loại và kích thước, ví dụ `sparse_large/sparse_n32000_m160000_s3.txt`
(đồ thị thưa, n = 32000, m = 160000, bộ thứ 3). Seed của mỗi tệp = FNV-1a(tên tệp) với gốc 20251209
và được ghi ở dòng `#` đầu tệp. Nguồn luôn là đỉnh 0.

## Bộ test benchmark (8 mức kích thước × 5 bộ mỗi mức)

| Nhóm (thư mục) | Loại | Các mức n | Giải thuật đo |
|---|---|---|---|
| `sparse_large` | ngẫu nhiên thưa, m = 5n | 250, 500, 1k, 2k, 4k, 8k, 16k, 32k | Dijkstra mảng/heap, Bellman–Ford |
| `dense` | ngẫu nhiên dày, mật độ 0,5 | 100, 150, 200, 300, 400, 600, 800, 1000 | cả 7 giải thuật |
| `sparse_small` | ngẫu nhiên thưa, m = 5n | 100 … 1000 | Floyd, n×Dijkstra mảng/heap |
| `chain` | chuỗi quét ngược (xấu nhất) / xuôi (tốt nhất) | 125 … 16000 | Bellman–Ford |
| `dij_worst` | DAG đầy đủ, mỗi cạnh gây 1 decrease-key | 50 … 800 | Dijkstra mảng/heap |
| `density` | mật độ 0,01 … 1,0 (9 mức) | n = 200, 300, 400 | Floyd vs n×Dijkstra |

Mọi đồ thị ngẫu nhiên có một chu trình "xương sống" qua mọi đỉnh nên đều liên thông mạnh.

## Đo đạc

* Mỗi (tệp, giải thuật): 1 lần chạy bản **đếm phép toán** (template `COUNT=true`, kiêm làm nóng bộ đệm) rồi
  **5 lần đo giờ** (`COUNT=false`, không có chi phí đếm). Mỗi mức kích thước = 5 bộ × 5 lần = 25 lần đo.
* Thời gian đo bằng `std::chrono::steady_clock`, không gồm đọc tệp.
* Phép toán cơ bản = số lần xét nới lỏng cạnh + số phép so sánh khóa (quét min / trong heap).
* Kết quả các giải thuật trên cùng tệp được so checksum ngay trong benchmark (phát hiện sai khi đo).
* Cột của `results/raw.csv`: `group,type,n,m,p,set,algorithm,kind,rep,time_ms,ops,relax,updates,heap_cmp,passes,checksum`.
* Cấu hình máy, trình biên dịch: xem `results/env.txt`.

## Nguồn tham khảo & công cụ AI

Cormen et al., *Introduction to Algorithms* (4th ed.), ch. 22–23; Levitin (3rd ed.), ch. 8–9;
Kleinberg–Tardos ch. 4, 6; Sedgewick–Wayne *Algorithms* (4th ed.) §4.4 (heap có chỉ mục).
Nhóm có sử dụng trợ lý AI (Claude) để hỗ trợ dựng khung mã, script và bản nháp báo cáo;
mọi thành viên đã đọc, chạy lại và chịu trách nhiệm giải thích từng dòng mã khi vấn đáp.
