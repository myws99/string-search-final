/*
 * 알고리즘 본체. algos.c에서 두 번 include된다.
 *   - COUNTING 이 0 : 시간 측정용 (카운터 없음, 이름 끝 _fast)
 *   - COUNTING 이 1 : 비교 횟수 측정용 (이름 끝 _count)
 * 같은 코드를 두 번 컴파일해서, 카운터가 실행 시간에 끼어들지 않게 한다.
 *
 * "비교 횟수" = 텍스트 문자와 패턴 문자를 한 번 비교한 횟수.
 * 반환값 = 찾은 일치 개수.
 */

#if COUNTING
#define FN(name) name##_count
#define EQ(a, b) (st->cmp++, (a) == (b))
#else
#define FN(name) name##_fast
#define EQ(a, b) ((a) == (b))
#endif

/* ---------- 기준선: 단순 검색 O(nm) ---------- */
long long FN(naive)(const unsigned char *T, long long n,
                    const unsigned char *P, int m, Stats *st)
{
    long long found = 0;
    for (long long i = 0; i + m <= n; i++) {
        int j = 0;
        while (j < m && EQ(T[i + j], P[j])) j++;
        if (j == m) found++;
    }
    (void)st;
    return found;
}

/* ---------- KMP (Knuth–Morris–Pratt, 1977) ---------- */
long long FN(kmp)(const unsigned char *T, long long n,
                  const unsigned char *P, int m, Stats *st)
{
    /* 실패 함수 pi[q] = P[0..q]의 접두사이면서 접미사인 가장 긴 길이 */
    int *pi = (int *)malloc(sizeof(int) * m);
    pi[0] = 0;
    for (int q = 1, k = 0; q < m; q++) {
        while (k > 0 && P[q] != P[k]) k = pi[k - 1];
        if (P[q] == P[k]) k++;
        pi[q] = k;
    }
    st->mem = (long long)sizeof(int) * m;

    long long found = 0;
    int q = 0;
    for (long long i = 0; i < n; i++) {
        /* 텍스트 포인터 i는 되돌아가지 않는다. 불일치하면 패턴 위치 q만 pi로 되돌린다.
           각 비교를 한 번만 하도록 while(1) 형태로 쓴다. */
        for (;;) {
            if (EQ(T[i], P[q])) { q++; break; }
            if (q == 0) break;
            q = pi[q - 1];
        }
        if (q == m) {
            found++;
            q = pi[q - 1];
        }
    }
    free(pi);
    return found;
}

/* ---------- Boyer–Moore–Horspool (1980) ---------- */
long long FN(horspool)(const unsigned char *T, long long n,
                       const unsigned char *P, int m, Stats *st)
{
    int shift[256];
    for (int c = 0; c < 256; c++) shift[c] = m;
    for (int j = 0; j < m - 1; j++) shift[P[j]] = m - 1 - j;
    st->mem = (long long)sizeof(shift);

    long long found = 0;
    long long i = 0;
    while (i + m <= n) {
        int j = m - 1;                       /* 오른쪽 → 왼쪽 비교 */
        while (j >= 0 && EQ(T[i + j], P[j])) j--;
        if (j < 0) found++;
        i += shift[T[i + m - 1]];            /* 창의 마지막 문자로 이동 */
    }
    return found;
}

/* ---------- Rabin–Karp (Karp–Rabin, 1987) ---------- */
long long FN(rabin_karp)(const unsigned char *T, long long n,
                         const unsigned char *P, int m, Stats *st)
{
    const unsigned long long q = st->q;      /* 모듈러 (소수) */
    const unsigned long long B = 256;
    unsigned long long h = 1;                /* B^(m-1) mod q */
    for (int k = 0; k < m - 1; k++) h = (h * B) % q;

    unsigned long long hp = 0, ht = 0;
    for (int k = 0; k < m; k++) {
        hp = (hp * B + P[k]) % q;
        ht = (ht * B + T[k]) % q;
    }
    st->mem = (long long)sizeof(unsigned long long) * 4;   /* hp, ht, h, q */

    long long found = 0, spurious = 0;
    for (long long i = 0; i + m <= n; i++) {
        if (hp == ht) {                      /* 해시가 같을 때만 문자 비교 */
            int j = 0;
            while (j < m && EQ(T[i + j], P[j])) j++;
            if (j == m) found++;
            else spurious++;                 /* 가짜 일치 (해시 충돌) */
        }
        if (i + m < n) {                     /* 창을 한 칸 민다: O(1) 갱신 */
            ht = (ht + q - (T[i] * h) % q) % q;
            ht = (ht * B + T[i + m]) % q;
        }
    }
    st->spurious = spurious;
    return found;
}

#undef FN
#undef EQ
