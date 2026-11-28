#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
/* assert 대신 직접 검사함: -DNDEBUG로 빌드해도 검사가 사라지지 않음. */
extern int32_t SumValsI32_c(int32_t,int32_t,int32_t,int32_t,
                    int32_t,int32_t,int32_t,int32_t);
/* SumValsI32_c를 직접 부르지 않고 이 보조 함수로 부름:
 * ebx esi edi ebp에 표시 값을 넣고, 인자 8개를 스택에 놓고 부른 뒤 표시 값이 그대로인지 확인함.
 * call 직전 esp는 16의 배수. */
typedef void (*any_fn)(void);
int32_t call_checked8(any_fn f, const int32_t v[8], int *clobbered);
static int sum_clobbered;
__asm__(
    ".text\n"
    ".globl call_checked8\n"
    ".type call_checked8, @function\n"
    ".intel_syntax noprefix\n"
    "call_checked8:\n"
    "    push ebx\n    push esi\n    push edi\n    push ebp\n"
    "    mov eax, [esp+20]\n"          /* f */
    "    mov edx, [esp+24]\n"          /* v */
    "    sub esp, 12\n"
    "    push dword ptr [edx+28]\n    push dword ptr [edx+24]\n"
    "    push dword ptr [edx+20]\n    push dword ptr [edx+16]\n"
    "    push dword ptr [edx+12]\n    push dword ptr [edx+8]\n"
    "    push dword ptr [edx+4]\n    push dword ptr [edx]\n"
    "    mov ebx, 0x11111111\n    mov esi, 0x22222222\n"
    "    mov edi, 0x33333333\n    mov ebp, 0x44444444\n"
    "    call eax\n"
    "    add esp, 44\n"
    "    cmp ebx, 0x11111111\n    jne 1f\n"
    "    cmp esi, 0x22222222\n    jne 1f\n"
    "    cmp edi, 0x33333333\n    jne 1f\n"
    "    cmp ebp, 0x44444444\n    je 2f\n"
    "1:  mov ecx, [esp+28]\n    mov dword ptr [ecx], 1\n"   /* *clobbered = 1 */
    "2:  pop ebp\n    pop edi\n    pop esi\n    pop ebx\n"
    "    ret\n"
    ".att_syntax prefix\n"
    ".size call_checked8, .-call_checked8\n");
static int failures = 0, checks = 0;
/* 실행 중인 검사 이름: 함수가 멈추면(ud2, 잘못된 메모리 읽기) 어느 검사였는지 알려 줌 */
static const char *volatile current = "";
static void on_crash(int sig) {
    const char *kind = sig == SIGILL ? "Illegal instruction (ud2: 미완성 함수?)"
                                     : "Segmentation fault (잘못된 주소를 읽음)";
    const char *msg[] = {"CRASH ", current, ": ", kind, "\n"};
    for (int i = 0; i < 5; ++i)
        if (write(STDOUT_FILENO, msg[i], strlen(msg[i])) < 0) break;
    _exit(128 + sig);
}
static void run(const int32_t v[8]) {
    static char what[192];
    int64_t want = 0;
    for (int i = 0; i < 8; ++i) want += v[i];
    snprintf(what, sizeof what, "SumValsI32_c(%d,%d,%d,%d,%d,%d,%d,%d)",
             v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]);
    current = what;
    int32_t got = call_checked8((any_fn)SumValsI32_c, v, &sum_clobbered);
    ++checks;
    if (got != (int32_t)want) {
        ++failures;
        printf("FAIL SumValsI32_c(%d,%d,%d,%d,%d,%d,%d,%d): got %d, want %d\n",
               v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7], got, (int32_t)want);
    }
}
int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);  /* 중간에 멈춰도 앞의 FAIL 줄이 보이게 */
    signal(SIGSEGV, on_crash);
    signal(SIGILL, on_crash);          /* ud2 에서 멈추면 어느 검사였는지 알려 줌 */
    int32_t v[8];
    /* 설명과 GDB 관찰에 쓰는 입력을 맨 앞에 둠: 1+2+...+8 = 36 */
    int32_t t1[8] = {1,2,3,4,5,6,7,8};                         run(t1);
    /* 인자 하나만 0이 아닌 경우를 위치마다: 빠뜨리거나 다른 칸을 읽으면 드러남 */
    for (int k = 0; k < 8; ++k) {
        for (int i = 0; i < 8; ++i) v[i] = 0;
        v[k] = 1000 * (k + 1);
        run(v);
        v[k] = -(k + 1);
        run(v);
    }
    /* 서로 다른 2의 거듭제곱: 한 인자를 두 번 더해도 드러남 */
    for (int i = 0; i < 8; ++i) v[i] = 1 << (3 * i);
    run(v);
    int32_t t2[8] = {-1,2,-3,4,-5,6,-7,8};                     run(t2);
    int32_t t3[8] = {0};                                       run(t3);
    /* 16비트를 넘는 값과 상위 비트가 켜진 값. 합은 int32 범위 안 */
    int32_t t4[8] = {100000,-200000,0x01000000,70000,-0x00FF0000,123456,-1,0x10000000};
    run(t4);
    int32_t t5[8] = {INT32_MIN,1,2,3,4,5,6,INT32_MAX};         run(t5);
    /* 피호출자 저장 레지스터: 바꿨다면 복원해야 함 */
    ++checks;
    if (sum_clobbered) {
        ++failures;
        printf("FAIL SumValsI32_c: ebx esi edi ebp 중 바뀐 값이 있음 (쓴 레지스터는 push/pop으로 복원)\n");
    }
    if (failures) {
        printf("%d of %d check(s) failed\n", failures, checks);
        return 1;
    }
    printf("PASS SumValsI32_c (%d checks)\n", checks);
    return 0;
}
