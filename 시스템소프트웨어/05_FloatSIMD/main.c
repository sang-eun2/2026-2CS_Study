#include <math.h>
#include <stdio.h>
#include <string.h>
/* assert 대신 직접 검사함: -DNDEBUG로 빌드해도 검사가 사라지지 않음.
 * 입력은 곱과 합이 binary32로 정확히 표현되는 값만 써서 ==로 비교함. */
extern void scalar_vector_mul_sum(float *,float *,float *,float *);
extern void simd_vector_mul_sum(float *,float *,float *,float *);
extern int compare_floats(float,float);
extern int compare_doubles(double,double);
static int failures = 0, checks = 0;
static void checkf(const char *what, float got, float want) {
    ++checks;
    if (got != want) { ++failures; printf("FAIL %s: got %g, want %g\n", what, got, want); }
}
static void checki(const char *what, int got, int want) {
    ++checks;
    if (got != want) { ++failures; printf("FAIL %s: got %d, want %d\n", what, got, want); }
}
typedef void (*vec_fn)(float *, float *, float *, float *);
static void test_vec(const char *name, vec_fn f, const float a[4], const float b[4]) {
    /* 일부러 16바이트 경계에서 4바이트 어긋난 위치에 둠(정렬을 가정한 movaps는 실패) */
    _Alignas(32) float A[8], B[8], R[8], S[3];
    memcpy(A + 1, a, 16); memcpy(B + 1, b, 16);
    for (int i = 0; i < 8; ++i) R[i] = -999.0f;      /* 앞뒤 칸은 그대로여야 함 */
    S[0] = S[2] = -999.0f; S[1] = 12345.0f;          /* *sum은 덮어써야 함(누적 아님) */
    f(A + 1, B + 1, R + 1, S + 1);
    char what[96];
    float sum = 0;
    for (int i = 0; i < 4; ++i) {
        snprintf(what, sizeof what, "%s result[%d]", name, i);
        checkf(what, R[1 + i], a[i] * b[i]);
        sum += a[i] * b[i];
    }
    snprintf(what, sizeof what, "%s *sum", name);  checkf(what, S[1], sum);
    snprintf(what, sizeof what, "%s result[-1] untouched", name); checkf(what, R[0], -999.0f);
    snprintf(what, sizeof what, "%s result[4] untouched", name);  checkf(what, R[5], -999.0f);
    snprintf(what, sizeof what, "%s sum[-1] untouched", name); checkf(what, S[0], -999.0f);
    snprintf(what, sizeof what, "%s sum[1] untouched", name); checkf(what, S[2], -999.0f);
}
static void test_cmp(int use_double) {
    struct { double a, b; int want; } t[] = {
        {1, 2, -1}, {2, 1, 1}, {2, 2, 0},
        {-1, -2, 1}, {-2, -1, -1},            /* 음수: 부호 있는 비교 분기(jl)로는 틀림 */
        {-3, 4, -1}, {5, -6, 1},
        {0.0, -0.0, 0}, {-0.0, 0.0, 0},
        {INFINITY, 1e30, 1}, {-INFINITY, -1e30, -1},
        {NAN, 1, -2}, {1, NAN, -2}, {NAN, NAN, -2},
    };
    char what[96];
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; ++i) {
        if (use_double) {
            snprintf(what, sizeof what, "compare_doubles(%g, %g)", t[i].a, t[i].b);
            checki(what, compare_doubles(t[i].a, t[i].b), t[i].want);
        } else {
            snprintf(what, sizeof what, "compare_floats(%g, %g)", t[i].a, t[i].b);
            checki(what, compare_floats((float)t[i].a, (float)t[i].b), t[i].want);
        }
    }
    /* float로는 같아지지만 double로는 다른 값: compare_doubles에 ucomiss를 쓰면 틀림 */
    if (use_double) {
        checki("compare_doubles(1, 1 + 2^-40)", compare_doubles(1.0, 1.0 + 0x1p-40), -1);
        checki("compare_doubles(1 + 2^-40, 1)", compare_doubles(1.0 + 0x1p-40, 1.0), 1);
    }
}
/* GCC의 실행 시점 검사로 AVX 사용 가능 여부를 확인한다. */
static int have_avx(void) {
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx") != 0;
}
static int rounding_demo(void) {
    float a[4] = {0x1p26f, 1.0f, -0x1p26f, 1.0f};
    float b[4] = {1, 1, 1, 1}, r_scalar[4], r_simd[4];
    float scalar = 12345, simd = 12345;
    puts("RUN rounding: scalar then SIMD");
    scalar_vector_mul_sum(a, b, r_scalar, &scalar);
    simd_vector_mul_sum(a, b, r_simd, &simd);
    printf("products: [%g, %g, %g, %g]\n",
           r_simd[0], r_simd[1], r_simd[2], r_simd[3]);
    printf("scalar sum = %g\nSIMD sum = %g\nexact real sum = 2\n", scalar, simd);
    for (int i = 0; i < 4; ++i) {
        checkf("rounding: scalar product", r_scalar[i], a[i]);
        checkf("rounding: SIMD product", r_simd[i], a[i]);
    }
    /* 지정한 합산 순서와 기본 최근접 짝수 반올림을 관찰한다. 기본 정답 검사와 분리한다. */
    checkf("rounding: sequential sum", scalar, 1);
    checkf("rounding: pairwise sum", simd, 0);
    if (failures) return 1;
    puts("OBSERVED specified rounding orders (scalar 1, SIMD 0)");
    return 0;
}
static void usage(const char *program) {
    fprintf(stderr, "Usage: %s [env|scalar|simd|float|double|rounding|all]\n", program);
}
int main(int argc, char **argv) {
    const char *mode = argc == 1 ? "all" : argv[1];
    if (argc > 2 || (strcmp(mode, "env") && strcmp(mode, "scalar") &&
        strcmp(mode, "simd") && strcmp(mode, "float") && strcmp(mode, "double") &&
        strcmp(mode, "rounding") && strcmp(mode, "all"))) {
        usage(argv[0]);
        return 2;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!strcmp(mode, "env")) {
        puts("ENV: Linux x86-64; float=4 bytes, double=8 bytes required");
        printf("sizeof(float)=%zu sizeof(double)=%zu\n", sizeof(float), sizeof(double));
        printf("AVX available: %s\n", have_avx() ? "yes" : "no");
        puts("ENV only: TODO functions were not called.");
        return have_avx() && sizeof(float) == 4 && sizeof(double) == 8 ? 0 : 2;
    }
    int all = !strcmp(mode, "all");
    if ((all || !strcmp(mode, "simd") || !strcmp(mode, "rounding")) && !have_avx()) {
        fputs("ENV ERROR: AVX is unavailable; use the designated Linux x86-64 server.\n", stderr);
        return 2;
    }
    if (!strcmp(mode, "rounding")) return rounding_demo();
    static const float a1[4] = {1, 2, 3, 4},       b1[4] = {5, 6, 7, 8};
    static const float a2[4] = {1.5f, -2, 3.25f, 4}, b2[4] = {2, 0.5f, -4, 8};
    static const float a3[4] = {1024, 0.25f, -8, 3}, b3[4] = {-0.5f, 16, 0.125f, 100};
    const float *as[] = {a1, a2, a3}, *bs[] = {b1, b2, b3};
    if (all || !strcmp(mode, "scalar")) {
        puts("RUN scalar");
        for (int k = 0; k < 3; ++k)
            test_vec("scalar_vector_mul_sum", scalar_vector_mul_sum, as[k], bs[k]);
    }
    if (all || !strcmp(mode, "simd")) {
        puts("RUN simd");
        for (int k = 0; k < 3; ++k)
            test_vec("simd_vector_mul_sum", simd_vector_mul_sum, as[k], bs[k]);
    }
    if (all || !strcmp(mode, "float")) {
        puts("RUN float");
        test_cmp(0);
    }
    if (all || !strcmp(mode, "double")) {
        puts("RUN double");
        test_cmp(1);
    }
    if (failures) {
        printf("%d of %d check(s) failed\n", failures, checks);
        return 1;
    }
    printf("PASS %s (%d checks)\n", mode, checks);
    return 0;
}
