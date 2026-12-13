#ifndef ALGOS_H
#define ALGOS_H

#include <stdlib.h>

typedef struct {
    long long cmp;                 /* 문자 비교 횟수 */
    long long mem;                 /* 전처리 테이블 크기 (바이트) */
    long long spurious;            /* Rabin–Karp 가짜 일치 수 */
    unsigned long long q;          /* Rabin–Karp 모듈러 */
} Stats;

typedef long long (*SearchFn)(const unsigned char *, long long,
                              const unsigned char *, int, Stats *);

#define DECL(name)                                                        \
    long long name##_fast(const unsigned char *, long long,               \
                          const unsigned char *, int, Stats *);           \
    long long name##_count(const unsigned char *, long long,              \
                           const unsigned char *, int, Stats *);

DECL(naive)
DECL(kmp)
DECL(horspool)
DECL(rabin_karp)

#undef DECL
#endif
