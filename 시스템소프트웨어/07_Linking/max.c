/* max.c: 라이브러리에 함께 묶지만 main은 부르지 않는 함수 */
int max(int *a, int n)
{
    int m = a[0];
    for (int i = 1; i < n; i++)
        if (a[i] > m)
            m = a[i];
    return m;
}
