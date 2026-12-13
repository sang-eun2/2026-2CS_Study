/* symbols/a.c: static 이름은 파일 안에만 (보충: static과 전역 심벌, 예시 ①) */
static int x = 1;                         /* nm: d x (지역) */
static int f(void) { return 10; }         /* nm: t f (지역) */

int from_a(void) { return x + f(); }      /* nm: T from_a (전역) → 1 + 10 = 11 */
