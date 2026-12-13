/* header/a.c: x를 사용만 한다 (USE_BAD_HEADER를 정의하면 잘못된 헤더를 씀) */
#ifdef USE_BAD_HEADER
#include "g_bad.h"
#else
#include "g.h"
#endif

int get_x(void) { return x; }    /* 좋은 헤더: a.o에 U x */
