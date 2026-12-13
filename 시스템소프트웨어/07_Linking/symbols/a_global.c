/* symbols/a_global.c: x에서만 static을 뺀 판 → b.o의 x와 정의가 둘 → multiple definition */
int x = 1;
static int f(void) { return 10; }

int from_a(void) { return x + f(); }
