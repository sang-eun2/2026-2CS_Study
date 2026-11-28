/* 컴파일러 결과와 비교할 C 기준 함수 (수정하지 마십시오)
 *   gcc -Og -S -masm=intel -fno-stack-protector -fno-asynchronous-unwind-tables reference.c -o reference_Og.s
 */
long pcount_r(unsigned long x)
{
    if (x == 0) return 0;
    return (x & 1) + pcount_r(x >> 1);
}

/* incr는 다른 파일(test_helpers.asm)에 있다고 보고 선언만 둠:
 * long incr(long *p, long val) { long x = *p; *p = x + val; return x; } */
long incr(long *p, long val);

long call_incr(long v, long d)
{
    long v1 = v;
    long v2 = incr(&v1, d);
    return v1 + v2;
}
