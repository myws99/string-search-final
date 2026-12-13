/*
 * 문자열 검색 알고리즘 비교 실험
 *   사용법: ./search [all|quick] > results/results.csv
 *     all   : 보고서용 전체 실험
 *     quick : 크기를 줄인 빠른 확인용
 *
 * 출력(CSV, 표준출력):
 *   experiment,algo,input,sigma,n,m,q,time_ms,cmp_per_char,matches,mem_bytes,spurious
 * 진행 상황은 표준에러로 출력한다.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "algos.h"

#define REPS 5
#define SEED 42ULL

/* ---------- 재현 가능한 난수 (splitmix64, seed 고정) ---------- */
static unsigned long long rng_state;
static void rng_seed(unsigned long long s) { rng_state = s; }
static unsigned long long rng_next(void)
{
    unsigned long long z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
static double rng_unit(void) { return (rng_next() >> 11) * (1.0 / 9007199254740992.0); }

/* ---------- 알고리즘 목록 ---------- */
typedef struct { const char *name; SearchFn fast, count; } Algo;
static const Algo ALGOS[] = {
    {"naive",      naive_fast,      naive_count},
    {"kmp",        kmp_fast,        kmp_count},
    {"horspool",   horspool_fast,   horspool_count},
    {"rabin_karp", rabin_karp_fast, rabin_karp_count},
};
#define NALGO 4
static const unsigned long long DEFAULT_Q = 1000000007ULL;

/* ---------- 입력 생성 ---------- */
static unsigned char *gen_random(long long n, int sigma)
{
    unsigned char *t = malloc(n);
    for (long long i = 0; i < n; i++) t[i] = 'a' + (unsigned char)(rng_next() % sigma);
    return t;
}

/* 영어 단어형 텍스트: 단어 45개, Zipf 빈도(k번째 단어 확률 ∝ 1/k), 공백으로 구분 */
static unsigned char *gen_words(long long n)
{
    static const char *W[45] = {
        "the", "of", "and", "to", "in", "a", "is", "that", "for", "it",
        "as", "was", "with", "be", "by", "on", "not", "he", "this", "are",
        "or", "his", "from", "at", "which", "but", "have", "an", "had", "they",
        "you", "were", "their", "one", "all", "we", "can", "her", "has", "there",
        "been", "if", "more", "when", "will"};
    double cdf[45], s = 0;
    for (int k = 0; k < 45; k++) { s += 1.0 / (k + 1); cdf[k] = s; }
    for (int k = 0; k < 45; k++) cdf[k] /= s;

    unsigned char *t = malloc(n);
    long long i = 0;
    while (i < n) {
        double u = rng_unit();
        int k = 0;
        while (k < 44 && cdf[k] < u) k++;
        for (const char *p = W[k]; *p && i < n; p++) t[i++] = (unsigned char)*p;
        if (i < n) t[i++] = ' ';
    }
    return t;
}

/* 파일 읽기 (없으면 NULL) */
static unsigned char *load_file(const char *path, long long *n_out)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *t = malloc(n > 0 ? n : 1);
    if (fread(t, 1, n, f) != (size_t)n) { fclose(f); free(t); return NULL; }
    fclose(f);
    *n_out = n;
    return t;
}

/* 텍스트에서 패턴을 잘라 온다 → 최소 1회 일치 보장 */
static unsigned char *cut_pattern(const unsigned char *T, long long n, int m)
{
    unsigned char *p = malloc(m);
    long long pos = (long long)(rng_next() % (unsigned long long)(n - m));
    memcpy(p, T + pos, m);
    return p;
}

/* ---------- 측정 ---------- */
static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

typedef struct { double time_ms; double cmp_per_char; long long matches, mem, spurious; } Result;

static Result measure(const Algo *A, const unsigned char *T, long long n,
                      const unsigned char *P, int m, unsigned long long q)
{
    Result r;
    double t[REPS];
    Stats st;
    long long found = 0;

    /* 1) 시간: 카운터 없는 버전을 REPS번 실행해 중앙값 */
    for (int k = 0; k < REPS; k++) {
        memset(&st, 0, sizeof st);
        st.q = q;
        double t0 = now_ms();
        found = A->fast(T, n, P, m, &st);
        t[k] = now_ms() - t0;
    }
    qsort(t, REPS, sizeof(double), cmp_double);
    r.time_ms = t[REPS / 2];

    /* 2) 비교 횟수: 카운터 버전을 1번 실행 (결과는 매번 같다) */
    memset(&st, 0, sizeof st);
    st.q = q;
    long long found2 = A->count(T, n, P, m, &st);
    if (found2 != found) {
        fprintf(stderr, "오류: %s 두 버전의 결과가 다름\n", A->name);
        exit(1);
    }
    r.cmp_per_char = (double)st.cmp / (double)n;
    r.matches = found;
    r.mem = st.mem;
    r.spurious = st.spurious;
    return r;
}

/* 네 알고리즘을 같은 입력으로 돌리고, 일치 개수가 다르면 즉시 중단 */
static void run_all_algos(const char *exp, const char *input, int sigma,
                          const unsigned char *T, long long n,
                          const unsigned char *P, int m, int only /* -1이면 전부 */)
{
    long long ref = -1;
    for (int a = 0; a < NALGO; a++) {
        if (only >= 0 && a != only) continue;
        Result r = measure(&ALGOS[a], T, n, P, m, DEFAULT_Q);
        if (ref < 0) ref = r.matches;
        else if (r.matches != ref) {
            fprintf(stderr, "정확성 오류: %s %s n=%lld m=%d (%lld != %lld)\n",
                    ALGOS[a].name, input, n, m, r.matches, ref);
            exit(1);
        }
        printf("%s,%s,%s,%d,%lld,%d,%llu,%.4f,%.4f,%lld,%lld,%lld\n",
               exp, ALGOS[a].name, input, sigma, n, m, DEFAULT_Q,
               r.time_ms, r.cmp_per_char, r.matches, r.mem, r.spurious);
        fflush(stdout);
    }
}

static const int MS[] = {4, 8, 16, 32, 64, 128, 256};
#define NM 7

/* 실험 1: 평균 입력 — 입력 종류 × 패턴 길이 */
static void exp_average(long long n)
{
    struct { const char *name; int sigma; } inputs[] = {
        {"random", 2}, {"random", 4}, {"random", 26}, {"words", 27}};
    for (int k = 0; k < 4; k++) {
        rng_seed(SEED + k);
        unsigned char *T = inputs[k].sigma == 27 ? gen_words(n)
                                                 : gen_random(n, inputs[k].sigma);
        for (int i = 0; i < NM; i++) {
            fprintf(stderr, "[average] %s σ=%d m=%d\n", inputs[k].name, inputs[k].sigma, MS[i]);
            unsigned char *P = cut_pattern(T, n, MS[i]);
            run_all_algos("average", inputs[k].name, inputs[k].sigma, T, n, P, MS[i], -1);
            free(P);
        }
        free(T);
    }
}

/* 실험 2: 최악 입력 — 텍스트 aaa…a, 패턴 aa…ab / baa…a */
static void exp_worst(long long n)
{
    unsigned char *T = malloc(n);
    memset(T, 'a', n);
    for (int i = 0; i < NM; i++) {
        int m = MS[i];
        unsigned char *P = malloc(m);

        memset(P, 'a', m); P[m - 1] = 'b';           /* aa…ab: 단순 검색의 최악 */
        fprintf(stderr, "[worst] aa..ab m=%d\n", m);
        run_all_algos("worst", "worst_ab", 2, T, n, P, m, -1);

        memset(P, 'a', m); P[0] = 'b';               /* baa…a: Horspool의 최악 */
        fprintf(stderr, "[worst] baa..a m=%d\n", m);
        run_all_algos("worst", "worst_ba", 2, T, n, P, m, -1);
        free(P);
    }
    free(T);
}

/* 실험 3: 텍스트 길이 n에 따른 시간 (σ=26, m=16) */
static void exp_scaling(const long long *ns, int cnt)
{
    for (int i = 0; i < cnt; i++) {
        rng_seed(SEED + 100);
        unsigned char *T = gen_random(ns[i], 26);
        unsigned char *P = cut_pattern(T, ns[i], 16);
        fprintf(stderr, "[scaling] n=%lld\n", ns[i]);
        run_all_algos("scaling", "random", 26, T, ns[i], P, 16, -1);
        free(P);
        free(T);
    }
}

/* 실험 4: Rabin–Karp 모듈러 q에 따른 가짜 일치와 시간 */
static void exp_rk_modulus(long long n)
{
    static const unsigned long long QS[] = {101ULL, 1009ULL, 10007ULL, 1000003ULL, 1000000007ULL};
    rng_seed(SEED + 200);
    unsigned char *T = gen_random(n, 26);
    unsigned char *P = cut_pattern(T, n, 16);
    for (int i = 0; i < 5; i++) {
        fprintf(stderr, "[rk_modulus] q=%llu\n", QS[i]);
        Result r = measure(&ALGOS[3], T, n, P, 16, QS[i]);
        printf("rk_modulus,rabin_karp,random,26,%lld,16,%llu,%.4f,%.4f,%lld,%lld,%lld\n",
               n, QS[i], r.time_ms, r.cmp_per_char, r.matches, r.mem, r.spurious);
        fflush(stdout);
    }
    free(P);
    free(T);
}

/* 실험 5: 실제 데이터 (data/english.txt, data/dna.txt가 있을 때만) */
static void exp_real(void)
{
    struct { const char *path, *name; int sigma; } files[] = {
        {"data/english.txt", "english", 0}, {"data/dna.txt", "dna", 4}};
    for (int k = 0; k < 2; k++) {
        long long n;
        unsigned char *T = load_file(files[k].path, &n);
        if (!T || n < 10000) {
            fprintf(stderr, "[real] %s 없음/너무 작음 → 건너뜀 (scripts/get_real_data.sh 실행)\n", files[k].path);
            free(T);
            continue;
        }
        int seen[256] = {0}, sigma = 0;           /* 실제 문자 종류 수 */
        for (long long i = 0; i < n; i++) if (!seen[T[i]]++) sigma++;
        rng_seed(SEED + 300 + k);
        for (int i = 0; i < NM; i++) {
            fprintf(stderr, "[real] %s (n=%lld, σ=%d) m=%d\n", files[k].name, n, sigma, MS[i]);
            unsigned char *P = cut_pattern(T, n, MS[i]);
            run_all_algos("real", files[k].name, sigma, T, n, P, MS[i], -1);
            free(P);
        }
        free(T);
    }
}

int main(int argc, char **argv)
{
    int quick = (argc > 1 && strcmp(argv[1], "quick") == 0);
    printf("experiment,algo,input,sigma,n,m,q,time_ms,cmp_per_char,matches,mem_bytes,spurious\n");

    if (quick) {
        static const long long ns[] = {100000, 300000, 1000000};
        exp_average(1000000);
        exp_worst(100000);
        exp_scaling(ns, 3);
        exp_rk_modulus(1000000);
    } else {
        static const long long ns[] = {100000, 300000, 1000000, 3000000, 10000000, 30000000};
        exp_average(10000000);
        exp_worst(1000000);
        exp_scaling(ns, 6);
        exp_rk_modulus(10000000);
    }
    exp_real();
    fprintf(stderr, "완료\n");
    return 0;
}
