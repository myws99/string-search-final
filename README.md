# 문자열 검색 알고리즘 비교: KMP · Horspool · Rabin–Karp

고급알고리즘 개인 프로젝트 · 박예진 (2026193223)

길이 n인 텍스트 T에서 길이 m인 패턴 P가 나타나는 **모든 위치**를 찾는 세 알고리즘을
기준선(단순 검색)과 함께 **같은 언어(C), 같은 컴파일 옵션, 같은 입력**으로 실행해 비교합니다.

| 알고리즘 | 핵심 아이디어 | 이론 복잡도 |
|---|---|---|
| 단순 검색 (기준선) | 모든 위치에서 왼쪽→오른쪽 비교 | 최악 O(nm) |
| KMP (1977) | 실패 함수 π로 텍스트 포인터를 되돌리지 않음 | O(n + m), 비교 ≤ 2n |
| Horspool (1980) | 오른쪽부터 비교, 창의 마지막 문자로 크게 이동 | 평균 O(n/m) 수준, 최악 O(nm) |
| Rabin–Karp (1987) | 창을 해시값으로 바꿔 O(1)에 갱신 | 기대 O(n + m), 최악 O(nm) |

## 빠른 실행

```bash
bash scripts/run_all.sh          # 전체 실험 (약 1분)
bash scripts/run_all.sh quick    # 작은 크기로 동작만 확인 (몇 초)
```

끝나면 `results/` 폴더에 다음 파일이 생깁니다.

| 파일 | 내용 |
|---|---|
| `results.csv` | 모든 측정값 (한 줄 = 조건 하나 × 알고리즘 하나) |
| `summary.txt` | 보고서에 쓸 주요 수치 표, n에 대한 log-log 기울기 |
| `avg_time.png`, `avg_cmp.png` | 평균 입력: 패턴 길이에 따른 시간, 문자당 비교 횟수 |
| `worst_cmp.png`, `worst_time.png` | 최악 입력 |
| `scaling.png` | 텍스트 길이 n에 따른 시간 (log-log) |
| `rk_modulus.png` | Rabin–Karp 모듈러 q에 따른 가짜 일치 수 |
| `real.png` | 실제 영어 원문, DNA 서열 (다운로드 성공 시) |
| `environment.txt` | 측정한 컴퓨터 정보 (CPU, OS, gcc 버전) |

## 필요한 것

- gcc (C 컴파일러), bash, curl
- Python 3 + `matplotlib`, `pandas` (그래프용, `run_all.sh`가 자동 설치 시도)

Linux, macOS, **GitHub Codespaces**(브라우저에서 저장소 → Code → Codespaces → Create)에서 그대로 실행됩니다.
Windows는 WSL이나 Codespaces를 쓰세요.

직접 단계별로 실행하려면:

```bash
gcc -O2 -Wall -o search src/main.c src/algos.c   # 1. 빌드
bash scripts/get_real_data.sh                     # 2. 실제 데이터 (선택)
./search all > results/results.csv                # 3. 측정
pip install -r requirements.txt                   # 4. 그래프 패키지
python3 scripts/plot_results.py                   # 5. 그래프
```

## 폴더 구조

```
src/
  algos_impl.h   네 알고리즘 구현 (이 파일이 핵심)
  algos.c        algos_impl.h를 두 번 컴파일: 시간 측정용(_fast) / 비교 횟수 측정용(_count)
  algos.h        공통 선언
  main.c         입력 생성, 측정, 정확성 검증, CSV 출력
scripts/
  run_all.sh         전체 재실행
  get_real_data.sh   실제 데이터 다운로드
  plot_results.py    그래프와 요약 생성
results/         실험 결과 (run_all.sh가 덮어씀)
data/            실제 데이터 (git에 올리지 않음, 스크립트로 다시 받음)
```

## 실험 설계

| 실험 | 입력 | 크기 |
|---|---|---|
| 평균 입력 | 무작위 σ=2, 4, 26 / 영어 단어형(단어 45개, Zipf 빈도) | n = 10⁷, m = 4, 8, …, 256 |
| 최악 입력 | 텍스트 `aaa…a`, 패턴 `aa…ab`(단순 검색 최악), `baa…a`(Horspool 최악) | n = 10⁶, m = 4 … 256 |
| 규모 | 무작위 σ=26, m=16 | n = 10⁵, 3×10⁵, …, 3×10⁷ |
| RK 모듈러 | 무작위 σ=26, m=16 | n = 10⁷, q = 101 … 10⁹+7 |
| 실제 데이터 | Project Gutenberg 영어 원문 6권, 대장균 유전체 | m = 4 … 256 |

- **시간**: `clock_gettime(CLOCK_MONOTONIC)`, 같은 조건 5회 실행의 **중앙값**
- **비교 횟수**: 텍스트 문자와 패턴 문자를 비교한 횟수 ÷ n. 카운터가 시간에 영향을 주지 않도록
  카운터 있는 버전을 따로 컴파일해 한 번 더 실행합니다.
- **메모리**: 전처리 테이블 크기 (KMP: 4m 바이트, Horspool: 1024 바이트, Rabin–Karp: 32 바이트)
- **정확성**: 네 알고리즘이 찾은 일치 개수가 하나라도 다르면 프로그램이 즉시 오류로 종료합니다.
- **재현성**: 난수는 seed 42로 고정된 splitmix64를 직접 구현해 사용 → 어느 컴퓨터에서도 같은 입력.
  평균 입력의 패턴은 텍스트에서 잘라 오므로 최소 1회 일치합니다.

## 데이터 출처

- 영어: Project Gutenberg (저작권 만료 도서) — Pride and Prejudice(1342), Moby Dick(2701),
  A Tale of Two Cities(98), The Adventures of Sherlock Holmes(1661), Frankenstein(84), War and Peace(2600)
- DNA: NCBI Nucleotide, *Escherichia coli* K-12 MG1655 complete genome (NC_000913.3)
- 그 밖의 입력은 모두 프로그램이 생성합니다. 개인정보가 들어간 데이터는 쓰지 않았습니다.

## 출처와 AI 사용

- 알고리즘: Knuth, Morris, Pratt (1977); Horspool (1980); Karp, Rabin (1987).
- 라이브러리: 측정 코드는 C 표준 라이브러리만 사용. 그래프에만 matplotlib, pandas 사용.
- AI 사용: 코드 초안과 실행 스크립트 작성에 Claude(Anthropic)를 사용했고, 자세한 내역은 보고서에 적었습니다.
