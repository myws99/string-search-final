#!/bin/bash
# 전체 실험을 처음부터 다시 실행한다: 빌드 -> 실제 데이터 받기 -> 측정 -> 그래프
# 사용법: bash scripts/run_all.sh          (전체, 약 1분)
#         bash scripts/run_all.sh quick    (작은 크기로 빠른 확인)
set -e
cd "$(dirname "$0")/.."
mkdir -p results data

echo "== 1. 빌드 (gcc -O2)"
gcc -O2 -Wall -o search src/main.c src/algos.c

echo "== 2. 실제 데이터"
bash scripts/get_real_data.sh || true

echo "== 3. 측정 (진행 상황은 아래에 표시)"
./search "${1:-all}" > results/results.csv

echo "== 4. 그래프"
python3 -c "import matplotlib, pandas" 2>/dev/null || python3 -m pip install -q -r requirements.txt || python3 -m pip install -q --break-system-packages -r requirements.txt
python3 scripts/plot_results.py

echo "== 실행 환경" | tee results/environment.txt
{
  echo "date: $(date)"
  echo "cpu: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | xargs)"
  echo "cores: $(nproc)"
  echo "os: $(. /etc/os-release && echo "$PRETTY_NAME")"
  echo "gcc: $(gcc --version | head -1)"
  echo "python: $(python3 --version)"
} | tee -a results/environment.txt

echo "완료: results/ 폴더를 확인하세요."
