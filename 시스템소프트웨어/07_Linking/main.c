/* main.c: sum을 선언만 하고 호출한다 (정의는 다른 파일) */
int sum(int *a, int n);          /* 선언: 저장 공간·코드를 만들지 않음 */

int array[2] = {1, 2};           /* 초기화된 전역 → .data, nm 기호 D */

int main(void)
{
    return sum(array, 2);        /* 참조: main.o에는 U sum으로 남음 → 종료 코드 3 */
}
