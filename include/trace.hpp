// trace.hpp — In bảng trạng thái để "chạy tay" (dùng cho báo cáo và vấn đáp).
#pragma once
#include <iomanip>
#include <ostream>
#include <string>
#include <vector>

#include "graph.hpp"

namespace sp {

inline void traceHeader(std::ostream& os, int n, const std::string& first) {
    os << std::setw(14) << std::left << first;
    for (int v = 0; v < n; ++v) os << std::setw(6) << std::right << ("v" + std::to_string(v));
    os << '\n';
}

inline void traceRow(std::ostream& os, const std::string& label, const std::vector<Weight>& d) {
    os << std::setw(14) << std::left << label;
    for (Weight x : d) os << std::setw(6) << std::right << fmtDist(x);
    os << '\n';
}

inline void traceParent(std::ostream& os, const std::string& label, const std::vector<int>& p) {
    os << std::setw(14) << std::left << label;
    for (int x : p) os << std::setw(6) << std::right << (x == NO_VERTEX ? std::string("-") : std::to_string(x));
    os << '\n';
}

}  // namespace sp
