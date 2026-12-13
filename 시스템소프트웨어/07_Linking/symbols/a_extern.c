/* symbols/a_extern.c: a.c의 두 정의를 extern 선언으로 바꾼 판 (예시 ②) */
extern int x;                             /* nm: U x → b.o의 D x에 연결 */
extern int f(void);                       /* nm: U f → b.o의 T f에 연결 */

int from_a(void) { return x + f(); }      /* 2 + 20 = 22 → main은 22 + 2 + 20 = 44 */
