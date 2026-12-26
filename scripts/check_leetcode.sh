#!/usr/bin/env bash
# Chạy các lời giải luyện tập trên VÍ DỤ của đề và so với đáp án mẫu.
# Bước nộp lên LeetCode/CSES nhóm tự làm và chụp ảnh "Accepted" đưa vào báo cáo.
set -u
cd "$(dirname "$0")/.."
fail=0
run() {  # run <ten> <binary> <input> <expected>
    got=$(printf "%b" "$3" | "./bin/$2" | tr '\n' ' ' | sed 's/ *$//')
    if [ "$got" == "$4" ]; then echo "  [OK]  $1: $got"; else echo "  [SAI] $1: duoc '$got', mong doi '$4'"; fail=1; fi
}
echo "LeetCode 743 - Network Delay Time"
run "vd1" lc_lc743_network_delay_time "4 2 3\n2 1 1\n2 3 1\n3 4 1\n" "2"
run "vd2" lc_lc743_network_delay_time "2 1 1\n1 2 1\n" "1"
run "vd3" lc_lc743_network_delay_time "2 2 1\n1 2 1\n" "-1"
echo "LeetCode 787 - Cheapest Flights Within K Stops"
run "vd1" lc_lc787_cheapest_flights_k_stops "4 0 3 1 5\n0 1 100\n1 2 100\n2 0 100\n1 3 600\n2 3 200\n" "700"
run "vd2" lc_lc787_cheapest_flights_k_stops "3 0 2 1 3\n0 1 100\n1 2 100\n0 2 500\n" "200"
run "vd3" lc_lc787_cheapest_flights_k_stops "3 0 2 0 3\n0 1 100\n1 2 100\n0 2 500\n" "500"
echo "LeetCode 1334 - Find the City With the Smallest Number of Neighbors"
run "vd1" lc_lc1334_city_smallest_neighbors "4 4 4\n0 1 3\n1 2 1\n1 3 4\n2 3 1\n" "3"
run "vd2" lc_lc1334_city_smallest_neighbors "5 2 6\n0 1 2\n0 4 8\n1 2 3\n1 4 2\n2 3 1\n3 4 1\n" "0"
echo "CSES 1671 - Shortest Routes I"
run "vd" lc_cses1671_shortest_routes_1 "3 4\n1 2 6\n1 3 2\n3 2 3\n1 3 4\n" "0 5 2"
echo "CSES 1672 - Shortest Routes II"
run "vd" lc_cses1672_shortest_routes_2 "4 3 5\n1 2 5\n1 3 9\n2 3 3\n1 2\n2 1\n1 3\n1 4\n3 2\n" "5 5 8 -1 3"
echo "CSES 1673 - High Score"
run "vd" lc_cses1673_high_score "4 5\n1 2 3\n2 4 -1\n1 3 -2\n3 4 7\n1 4 4\n" "5"
run "chu trinh duong" lc_cses1673_high_score "3 3\n1 2 1\n2 1 1\n2 3 1\n" "-1"
exit $fail
