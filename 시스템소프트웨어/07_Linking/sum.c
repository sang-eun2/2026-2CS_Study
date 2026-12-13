/* sum.c: sum의 정의 */
static int calls;                /* 파일 안에서만 보이는 정적 변수 → .bss, nm 기호 b (지역 심벌) */

int sum(int *a, int n)           /* 전역 함수 → .text, nm 기호 T */
{
    int s = 0;                   /* 비 static 지역 변수 → 스택, 심벌 아님 */
    calls++;
    for (int i = 0; i < n; i++)
        s += a[i];
    return s;
}
