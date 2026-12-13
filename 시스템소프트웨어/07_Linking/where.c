/* where.c: PIE 실행 파일의 실행 주소는 실행마다 바뀐다 (ASLR) */
#include <stdio.h>

int sum(int *a, int n);

int main(void)
{
    printf("%p\n", (void *)sum); /* 끝 세 자리(페이지 안 위치)는 nm의 배치 주소와 같음 */
    return 0;
}
