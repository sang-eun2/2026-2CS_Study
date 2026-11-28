#define _XOPEN_SOURCE 700  /* sigaltstack: -std=c11에서도 선언이 보이게 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
/* 사용법: ./procs        모든 검사
 *         ./procs rec    pcount_r만 (Part 2)
 *         ./procs incr   call_incr만 (Part 3)
 * assert 대신 직접 검사함: -DNDEBUG로 빌드해도 검사가 사라지지 않음. */
extern long pcount_r(unsigned long);
extern long call_incr(long, long);
/* test_helpers.asm: rbx rbp r12-r15에 표시 값을 넣고 f(a, b)를 부름 */
typedef void (*any_fn)(void);
extern long call_checked(any_fn f, long a, long b);
/* test_helpers.asm의 incr와 call_checked가 기록함 */
int incr_calls, incr_misaligned, incr_badptr, callee_clobbered;
long stack_used;      /* f가 스택을 쓴 깊이(바이트) */
int stack_misaligned;  /* f 안의 call 직전 rsp가 16의 배수가 아니었으면 1 */

static int failures = 0, checks = 0;
/* 실행 중인 검사 이름: 함수가 멈추면(ud2, 잘못된 메모리 접근) 어느 검사였는지 알려 줌 */
static const char *volatile current = "";
static void on_crash(int sig) {
    const char *kind = sig == SIGILL ? "Illegal instruction (ud2: 미완성 함수?)"
                                     : "Segmentation fault (잘못된 주소, 또는 끝나지 않는 재귀)";
    const char *msg[] = {"CRASH ", current, ": ", kind, "\n"};
    for (int i = 0; i < 5; ++i)
        if (write(STDOUT_FILENO, msg[i], strlen(msg[i])) < 0) break;
    _exit(128 + sig);
}
static void check(const char *what, long got, long want) {
    ++checks;
    if (got != want) {
        ++failures;
        printf("FAIL %s: got %ld, want %ld\n", what, got, want);
    }
}
static void check_flag(const char *what, int ok, const char *why) {
    ++checks;
    if (!ok) {
        ++failures;
        printf("FAIL %s: %s\n", what, why);
    }
}
/* x의 비트 길이: 재귀라면 이만큼 더 깊이 호출됨 */
static int bit_length(unsigned long x) {
    int n = 0;
    for (; x; x >>= 1) ++n;
    return n;
}
/* Part 2: 각 호출이 x & 1을 남겨 두고 다음 호출의 결과에 더함 */
static void test_rec(void) {
    static const struct { unsigned long x; long want; } cases[] = {
        {11, 3},                       /* 강의 예 0b1011: GDB 관찰에 쓰므로 맨 앞 */
        {0, 0}, {1, 1}, {2, 1}, {3, 2},
        {0xFF, 8},
        {0x8000000000000000UL, 1},     /* 최상위 비트: 부호 있는 이동(sar)이면 끝나지 않음 */
        {0xF000000000000001UL, 5},     /* 상위 32비트: edi만 보면 틀림 */
        {0x5555555555555555UL, 32},
        {~0UL, 64},
    };
    static char what[96];
    for (unsigned k = 0; k < sizeof cases / sizeof cases[0]; ++k) {
        snprintf(what, sizeof what, "pcount_r(%#lx)", cases[k].x);
        current = what;
        callee_clobbered = stack_misaligned = 0;
        long got = call_checked((any_fn)pcount_r, (long)cases[k].x, 0);
        check(what, got, cases[k].want);
        check_flag(what, !callee_clobbered,
                   "rbx rbp r12-r15 중 바뀐 값이 있음 (push/pop으로 복원했는가)");
        /* 재귀라면 호출마다 복귀 주소 8바이트 이상: 비트 길이 + 1번 호출됨 */
        check_flag(what, stack_used >= 8L * (bit_length(cases[k].x) + 1),
                   "스택이 재귀 깊이만큼 쌓이지 않음 (반복문으로 구현했는가)");
        check_flag(what, !stack_misaligned,
                   "재귀 call 직전 rsp가 16의 배수가 아님 (push/pop 개수 확인)");
    }
}
/* Part 3: 주소가 필요한 지역 변수는 스택에, call 직전 rsp는 16의 배수 */
static void test_incr(void) {
    static const struct { long v, d; } cases[] = {
        {15213, 3000},                 /* 강의 예: v1 = 18213, v2 = 15213 */
        {0, 0}, {-5, 2}, {-1, 1},
        {1L << 40, 7},                 /* 64비트 값 */
    };
    static char what[96];
    for (unsigned k = 0; k < sizeof cases / sizeof cases[0]; ++k) {
        long v = cases[k].v, d = cases[k].d;
        snprintf(what, sizeof what, "call_incr(%ld, %ld)", v, d);
        current = what;
        incr_calls = incr_misaligned = incr_badptr = callee_clobbered = 0;
        long got = call_checked((any_fn)call_incr, v, d);
        check(what, got, (v + d) + v);
        check_flag(what, incr_calls == 1, "incr를 정확히 한 번 불러야 함");
        check_flag(what, !incr_misaligned, "call incr 직전 rsp가 16의 배수가 아님");
        check_flag(what, !incr_badptr, "&v1이 call_incr의 스택 프레임 안이 아님");
        check_flag(what, !callee_clobbered, "rbx rbp r12-r15 중 바뀐 값이 있음");
    }
}
int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);  /* 중간에 멈춰도 앞의 FAIL 줄이 보이게 */
    /* 스택이 넘쳐도 CRASH 줄을 쓸 수 있도록 신호 처리용 스택을 따로 둠 */
    static char altstack[1 << 16];
    stack_t ss = {.ss_sp = altstack, .ss_size = sizeof altstack, .ss_flags = 0};
    sigaltstack(&ss, NULL);
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_crash;
    sa.sa_flags = SA_ONSTACK;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    const char *part = argc > 1 ? argv[1] : "all";
    int all = !strcmp(part, "all");
    int rec = all || !strcmp(part, "rec");
    int inc = all || !strcmp(part, "incr");
    if (!rec && !inc) {
        printf("usage: %s [rec|incr]\n", argv[0]);
        return 2;
    }
    if (rec) test_rec();
    if (inc) test_incr();
    if (failures) {
        printf("%d of %d check(s) failed\n", failures, checks);
        return 1;
    }
    printf("PASS %s (%d checks)\n", part, checks);
    return 0;
}
