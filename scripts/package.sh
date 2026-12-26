#!/usr/bin/env bash
# Đóng gói bài nộp: báo cáo, slide, mã nguồn, bộ test (kể cả tests/bench), đồ thị, số liệu CSV.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p dist
OUT="dist/BTL_PTTKTT_De10.zip"
rm -f "$OUT"
zip -qr "$OUT" README.md Makefile include src leetcode scripts tests results figures \
    report/BaoCao_De10.pdf report/part*.md report/style.css report/traces \
    slides/Slide_De10.pdf slides/slides.html -x "*.DS_Store"
ls -lh "$OUT"
