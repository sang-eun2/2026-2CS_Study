; float/double VALUES arrive in xmm0=a, xmm1=b; int result goes in eax.
; Return -2 for unordered (NaN), -1 for a<b, 0 for a==b, 1 for a>b.
; After ucomis*, handle PF=1 before testing CF or ZF.
; No helper calls are needed. Keep global names and return on every path.
section .text
global compare_floats
global compare_doubles
compare_floats:
    ucomiss xmm0, xmm1          ; TODO 1: 하위 float 비교 → ZF·PF·CF 설정
    jp .unordered               ; TODO 2: PF=1 → NaN(unordered), 가장 먼저 검사
    jb .less                    ;         CF=1 → a < b
    ja .greater                 ;         CF=0, ZF=0 → a > b
    mov eax, 0                  ;         남은 경우 ZF=1 → a == b (mov는 플래그를 바꾸지 않음)
    ret
.unordered:
    mov eax, -2
    ret
.less:
    mov eax, -1
    ret
.greater:
    mov eax, 1
    ret
compare_doubles:
    ucomisd xmm0, xmm1          ; TODO 3: 하위 double 비교 (float로 변환하지 않음)
    jp .unordered               ; TODO 4: PF=1 → NaN(unordered), 가장 먼저 검사
    jb .less                    ;         CF=1 → a < b
    ja .greater                 ;         CF=0, ZF=0 → a > b
    mov eax, 0                  ;         남은 경우 ZF=1 → a == b
    ret
.unordered:
    mov eax, -2
    ret
.less:
    mov eax, -1
    ret
.greater:
    mov eax, 1
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
