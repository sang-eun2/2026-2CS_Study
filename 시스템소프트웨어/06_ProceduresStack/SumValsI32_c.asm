; 함수 호출과 스택 인자 (32비트 i386): 선택 실습
;
; int32_t SumValsI32_c(int32_t a1, ..., int32_t a8)
;   32비트 cdecl 호출 규약에서는 인자가 모두 스택으로 온다.
;   push ebp / mov ebp, esp 뒤 [ebp]=이전 ebp, [ebp+4]=복귀 주소,
;   첫 인자는 [ebp+8], 그다음부터 4바이트씩 [ebp+36]까지. 반환값은 eax.
;   ebp는 피호출자 저장 레지스터라 pop ebp로 복원한다.

section .text
global SumValsI32_c

SumValsI32_c:
    push ebp                    ; 호출자의 ebp 보관
    mov ebp, esp                ; 프레임 기준 고정
    mov eax, [ebp+8]            ; a1
    add eax, [ebp+12]           ; + a2
    add eax, [ebp+16]           ; + a3
    add eax, [ebp+20]           ; + a4
    add eax, [ebp+24]           ; + a5
    add eax, [ebp+28]           ; + a6
    add eax, [ebp+32]           ; + a7
    add eax, [ebp+36]           ; + a8
    pop ebp                     ; 호출자의 ebp 복원
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
