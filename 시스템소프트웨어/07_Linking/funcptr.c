/* funcptr.c: 함수 포인터로 부르면 call *%reg (간접 호출), 직접 부르면 call rel32 (e8) */
int sum(int *a, int n);

int array[2] = {1, 2};

int main(void)
{
    int (*volatile f)(int *, int) = sum; /* volatile: 컴파일러가 직접 호출로 바꾸지 못하게 */
    return sum(array, 2) + f(array, 2);  /* e8 xx xx xx xx  /  ff d0 같은 call *%rax */
}
