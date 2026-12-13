/* symbols/b.c: 같은 철자의 전역 x, f를 정의한다 */
int x = 2;                                /* nm: D x */
int f(void) { return 20; }                /* nm: T f */

int from_a(void);

int main(void)
{
    return from_a() + x + f();            /* 11 + 2 + 20 = 33 */
}
