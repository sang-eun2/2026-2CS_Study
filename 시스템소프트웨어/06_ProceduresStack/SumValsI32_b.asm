; 함수 호출과 스택 인자 (64비트): 학생이 완성하는 파일
;
; int32_t SumValsI32_b(int32_t a1, ..., int32_t a8)
;   처음 여섯 개는 레지스터로: edi esi edx ecx r8d r9d
;   일곱째·여덟째는 스택으로: push rbp / mov rbp, rsp 뒤 [rbp+16], [rbp+24]
;   반환값은 eax
;
; [인자 위치] System V AMD64 ABI: 정수 인자 1~6은 rdi rsi rdx rcx r8 r9
;   (int32_t라 하위 32비트 edi esi edx ecx r8d r9d), 7·8번째는 호출자가 스택에 둠.
;   스택 칸은 8바이트 간격이지만 값은 4바이트라 dword로 읽는다.
;
; [+16/+24인 이유] 진입 직후 [rsp]=복귀 주소, [rsp+8]=a7, [rsp+16]=a8.
;   push rbp로 rsp가 8 내려가고 mov rbp, rsp로 그 자리를 고정하면
;   [rbp]=저장한 이전 rbp, [rbp+8]=복귀 주소, [rbp+16]=a7, [rbp+24]=a8.
;   ([rbp+8]을 읽으면 복귀 주소가 더해져 합만 틀린다.)
;
; [rbp 복원] rbp는 피호출자 저장 레지스터이므로, 프레임 기준으로 바꿔 쓴 뒤
;   ret 전에 pop rbp로 호출자의 값을 되돌린다. rsp는 함수 안에서 바꾸지 않았으므로
;   pop rbp 직후 rsp는 다시 복귀 주소를 가리킨다.

section .text
global SumValsI32_b
SumValsI32_b:
    push rbp                    ; 호출자의 rbp 보관 (피호출자 저장)
    mov rbp, rsp                ; 프레임 기준 고정: [rbp+16]=a7, [rbp+24]=a8
    mov eax, edi                ; eax = a1
    add eax, esi                ; + a2
    add eax, edx                ; + a3
    add eax, ecx                ; + a4
    add eax, r8d                ; + a5
    add eax, r9d                ; + a6
    add eax, dword [rbp+16]     ; + a7 (스택 인자, 4바이트만 읽음)
    add eax, dword [rbp+24]     ; + a8 (다음 8바이트 칸)
    pop rbp                     ; 호출자의 rbp 복원, rsp는 다시 복귀 주소를 가리킴
    ret                         ; 반환값 eax

section .note.GNU-stack noalloc noexec nowrite progbits
