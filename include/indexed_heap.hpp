// indexed_heap.hpp — Heap nhị phân cực tiểu CÓ CHỈ MỤC (indexed binary min-heap).
// Khác priority_queue của STL: mỗi đỉnh chỉ xuất hiện tối đa MỘT lần trong heap,
// và mảng pos[] cho biết đỉnh v đang ở vị trí nào => giảm khóa (decrease-key)
// trong O(log n) mà không phải chèn bản sao.
//
// Bất biến:  (1) key[heap[i]] >= key[heap[(i-1)/2]]  với mọi i > 0  (tính chất heap)
//            (2) heap[pos[v]] == v  với mọi v đang ở trong heap, pos[v] = -1 nếu không.
// Lỗi hay gặp khi cài (thường bị hỏi khi vấn đáp): quên cập nhật pos[] khi hoán đổi
// hai nút => decrease-key sửa nhầm vị trí và heap hỏng.
#pragma once
#include <cstdint>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace sp {

template <bool COUNT = false>
class IndexedMinHeap {
public:
    explicit IndexedMinHeap(int n, std::uint64_t* cmpCounter = nullptr)
        : pos_(n, -1), key_(n, INF), cmp_(cmpCounter) {
        heap_.reserve(n);
    }

    bool empty() const { return heap_.empty(); }
    bool contains(int v) const { return pos_[v] != -1; }

    // Thêm đỉnh v với khóa k (v chưa có trong heap).
    void push(int v, Weight k) {
        key_[v] = k;
        pos_[v] = static_cast<int>(heap_.size());
        heap_.push_back(v);
        siftUp(pos_[v]);
    }

    // Giảm khóa của v (đang trong heap) xuống k <= key cũ: chỉ cần đẩy lên.
    void decreaseKey(int v, Weight k) {
        key_[v] = k;
        siftUp(pos_[v]);
    }

    // Lấy ra đỉnh có khóa nhỏ nhất.
    int popMin() {
        int top = heap_[0];
        swapNodes(0, static_cast<int>(heap_.size()) - 1);
        heap_.pop_back();
        pos_[top] = -1;
        if (!heap_.empty()) siftDown(0);
        return top;
    }

private:
    std::vector<int> heap_;   // heap_[i] = đỉnh ở vị trí i
    std::vector<int> pos_;    // pos_[v]  = vị trí của v trong heap_ (-1 nếu không có)
    std::vector<Weight> key_; // key_[v]  = khóa (dist tạm thời) của v
    std::uint64_t* cmp_;      // con trỏ tới bộ đếm phép so sánh (khi COUNT)

    bool less(int i, int j) {
        if constexpr (COUNT) ++*cmp_;
        return key_[heap_[i]] < key_[heap_[j]];
    }
    void swapNodes(int i, int j) {
        std::swap(heap_[i], heap_[j]);
        pos_[heap_[i]] = i;   // cập nhật vị trí — KHÔNG được quên
        pos_[heap_[j]] = j;
    }
    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!less(i, p)) break;
            swapNodes(i, p);
            i = p;
        }
    }
    void siftDown(int i) {
        int sz = static_cast<int>(heap_.size());
        while (true) {
            int l = 2 * i + 1, r = l + 1, best = i;
            if (l < sz && less(l, best)) best = l;
            if (r < sz && less(r, best)) best = r;
            if (best == i) break;
            swapNodes(i, best);
            i = best;
        }
    }
};

}  // namespace sp
