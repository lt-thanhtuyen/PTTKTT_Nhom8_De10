# Makefile — Đề 10: Đường đi ngắn nhất (C++17)
CXX      ?= clang++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
PY       ?= .venv/bin/python
BIN      := bin
HDRS     := $(wildcard include/*.hpp)

all: $(BIN)/sp $(BIN)/gen_data $(BIN)/test_correctness $(BIN)/benchmark $(BIN)/anomaly_check leetcode

$(BIN)/%: src/%.cpp $(HDRS)
	@mkdir -p $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN)/sp: src/sp_cli.cpp $(HDRS)
	@mkdir -p $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

# Bài luyện tập: mỗi tệp là một lời giải độc lập + main() đọc stdin
LC_SRC := $(wildcard leetcode/*.cpp)
LC_BIN := $(patsubst leetcode/%.cpp,$(BIN)/lc_%,$(LC_SRC))
leetcode: $(LC_BIN)
$(BIN)/lc_%: leetcode/%.cpp
	@mkdir -p $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

tests: $(BIN)/gen_data           ## sinh toàn bộ bộ test (seed cố định)
	./$(BIN)/gen_data tests
	cd tests && find bench small -type f | sort | xargs shasum -a 256 > CHECKSUMS.sha256

verify-tests:                    ## kiểm tra bộ test sinh lại giống hệt bản gốc
	cd tests && shasum -a 256 -c CHECKSUMS.sha256 --quiet && echo "Bo test khop checksum"

check: $(BIN)/test_correctness   ## kiểm thử tính đúng
	./$(BIN)/test_correctness tests

check-leetcode: leetcode         ## chạy lời giải luyện tập trên ví dụ đề bài
	bash scripts/check_leetcode.sh

bench: $(BIN)/benchmark          ## đo đạc (mất khoảng 15-30 phút)
	./$(BIN)/benchmark --tests tests --out results/raw.csv --reps 5

plots:                           ## tổng hợp CSV + vẽ đồ thị từ số liệu thô
	$(PY) scripts/plot.py results/raw.csv
	$(PY) scripts/draw_diagrams.py

clean:
	rm -rf $(BIN)

.PHONY: all leetcode tests verify-tests check check-leetcode bench plots report package clean
