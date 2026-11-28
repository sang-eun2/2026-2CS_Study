; 테스트 전용 보조 함수 (수정하지 마십시오)
;
; incr         : call_incr 가 부르는 함수. 일을 한 뒤 다음을 기록함
;                - call 직전 rsp 가 16의 배수였는지
;                - 받은 주소가 호출한 함수의 스택 프레임 안인지
;                  (call incr 직전 rsp 이상, call_incr 의 복귀 주소 아래)
;                - 호출자 저장 레지스터(rcx rdx rsi rdi r8-r11)를 일부러 흐트러뜨림
; call_checked : 피호출자 저장 레지스터(rbx rbp r12-r15)에 표시 값을 넣고 f 를 부른 뒤
;                값이 그대로인지 확인함. 또 f 아래 스택을 표시 값으로 채워 두었다가
;                - stack_used      : f 가 스택을 얼마나 깊이 썼는지(바이트)
;                - stack_misaligned: f 안에서 한 call 의 복귀 주소가 16의 배수 + 8 자리가 아니면 1
;                                    (call 직전 rsp 가 16의 배수가 아니었다는 뜻)

default rel
section .text
global incr
global call_checked
extern incr_calls, incr_misaligned, incr_badptr, callee_clobbered, stack_used, stack_misaligned

section .bss
checked_rsp: resq 1             ; call_checked 가 f 를 부를 때의 rsp
checked_fn:  resq 1             ; 그 f 의 주소

section .text

; long incr(long *p, long val): x = *p; *p = x + val; return x;
incr:
    inc dword [incr_calls]
    lea rax, [rsp+8]            ; call 직전의 rsp
    test al, 15
    jz .aligned
    mov dword [incr_misaligned], 1
.aligned:
    cmp rdi, rax                ; p >= call incr 직전 rsp
    jb .badptr
    mov rdx, [checked_rsp]      ; checked_rsp - 8 은 call_incr 의 복귀 주소 칸
    sub rdx, 16                 ; p + 8 <= checked_rsp - 8
    cmp rdi, rdx
    jbe .ptr_ok
.badptr:
    mov dword [incr_badptr], 1
.ptr_ok:
    mov rax, [rdi]              ; x = *p (반환값)
    add rsi, rax
    mov [rdi], rsi              ; *p = x + val
    mov rcx, 0x0BADC0DE0BADC0DE ; 호출자 저장 레지스터는 바뀌어도 됨
    mov rdx, rcx
    mov rsi, rcx
    mov rdi, rcx
    mov r8, rcx
    mov r9, rcx
    mov r10, rcx
    mov r11, rcx
    ret

; long call_checked(void (*f)(void), long a, long b): f(a, b) 를 부름
call_checked:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8                  ; 8 + 48 + 8 = 64: call 직전 16의 배수
    mov [checked_rsp], rsp
    mov [checked_fn], rdi
    mov r8, 0x5A5A5A5A5A5A5A5A  ; f 가 쓸 스택(rsp 아래 4096바이트)을 표시 값으로 채움
    lea r9, [rsp-4096]
.paint:
    mov [r9], r8
    add r9, 8
    cmp r9, rsp
    jb .paint
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rbx, 0x1111111111111111
    mov rbp, 0x2222222222222222
    mov r12, 0x3333333333333333
    mov r13, 0x4444444444444444
    mov r14, 0x5555555555555555
    mov r15, 0x6666666666666666
    call rax
    mov r8, 0x5A5A5A5A5A5A5A5A  ; 아래에서부터 훑음 (반환값 rax 는 건드리지 않음)
    lea r9, [rsp-4096]
    mov r10, [checked_fn]       ; [f, f+4096) 안의 값 = f 안의 call 이 남긴 복귀 주소
    lea r11, [r10+4096]
    mov rdi, rsp                ; 처음 바뀐 칸(가장 깊은 곳)
.scan:
    cmp r9, rsp
    jae .scanned
    mov rcx, [r9]
    cmp rcx, r8
    je .next
    cmp rdi, rsp
    jne .seen
    mov rdi, r9
.seen:
    cmp rcx, r10
    jb .next
    cmp rcx, r11
    jae .next
    mov rsi, r9                 ; 복귀 주소 칸은 16의 배수 + 8 이어야 함
    and esi, 15
    cmp esi, 8
    je .next
    mov dword [stack_misaligned], 1
.next:
    add r9, 8
    jmp .scan
.scanned:
    mov rdx, rsp
    sub rdx, rdi
    mov [stack_used], rdx
    mov rcx, 0x1111111111111111
    cmp rbx, rcx
    jne .clobbered
    mov rcx, 0x2222222222222222
    cmp rbp, rcx
    jne .clobbered
    mov rcx, 0x3333333333333333
    cmp r12, rcx
    jne .clobbered
    mov rcx, 0x4444444444444444
    cmp r13, rcx
    jne .clobbered
    mov rcx, 0x5555555555555555
    cmp r14, rcx
    jne .clobbered
    mov rcx, 0x6666666666666666
    cmp r15, rcx
    je .done
.clobbered:
    mov dword [callee_clobbered], 1
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
