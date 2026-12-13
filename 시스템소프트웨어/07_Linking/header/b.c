/* header/b.c: x의 정의는 이 파일 한 곳 */
#ifdef USE_BAD_HEADER
#include "g_bad.h"               /* 잘못된 헤더: 여기서도 x 정의 → multiple definition */
#else
#include "g.h"
int x = 0;                       /* the one definition */
#endif

int get_x(void);

int main(void) { return get_x(); }
