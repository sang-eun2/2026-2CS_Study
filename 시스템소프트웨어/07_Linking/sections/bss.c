/* sections/bss.c: .data는 초기값을 파일에 저장, .bss는 크기만 기록 */
int x = 7;                       /* .data (D) */
int y = 0;                       /* .bss  (B): 0으로 초기화하면 .bss, 그래도 강한 정의 */
int z;                           /* .bss  (B), -fcommon이면 .o에서 COMMON (C) */
int big[262144];                 /* .bss  (B), 1 MB지만 .o 파일은 커지지 않음 */

int main(void) { return x + y + z + big[0]; }   /* 7 */
