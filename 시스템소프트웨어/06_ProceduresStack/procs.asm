; 함수 호출과 스택 Part 2·3: 학생이 완성하는 파일
;
; Part 2  long pcount_r(unsigned long x)
;           x == 0 이면 0, 아니면 (x & 1) + pcount_r(x >> 1)
;           x & 1 은 다음 호출이 끝날 때까지 살아 있어야 함
;
; Part 3  long call_incr(long v, long d)
;           long v1 = v;
;           long v2 = incr(&v1, d);   ; incr 는 test_helpers.asm 에 있음
;           return v1 + v2;
;           v1 의 주소를 넘기므로 v1 은 스택에 둠
;
; [rbx를 고른 이유] x & 1 은 재귀 call 뒤에도 필요하다. rcx 같은 호출자 저장
;   레지스터는 다음 호출이 덮어써도 되므로(예: pcount_r(2) → got 2, want 1) 틀린다.
;   rbx는 피호출자 저장 레지스터라 모든 호출이 push rbx / pop rbx로 되돌려 주므로
;   call 뒤에도 내 값이 그대로 남는다. 내가 rbx를 쓰기 전에도 같은 약속으로 보관·복원한다.
;   또 진입 때 rsp ≡ 8 (mod 16)이므로 push rbx 한 번으로 call 직전 rsp가 16의 배수가 된다.
;
; [확보 크기를 고른 이유] call_incr 진입 때 rsp ≡ 8 (mod 16). 8바이트 v1 하나면
;   sub rsp, 8로도 정렬은 맞지만, gcc(-Og/-O1)와 같은 24바이트(16의 배수 + 8)를 골라
;   v1을 [rsp+8]에 둔다. 24 + 복귀 주소 8 = 32이므로 call incr 직전 rsp가 16의 배수다.
;   (16을 고르면 나머지가 8이 되어 정렬 검사에서 FAIL.)
;
; [v1을 다시 읽는 곳] incr가 *p를 바꾸고 rdi rsi 등 호출자 저장 레지스터를 흐트러뜨리므로,
;   call 뒤 add rax, [rsp+8]에서 v1을 메모리(스택)에서 다시 읽는다.

default rel
section .text
global pcount_r
global call_incr
extern incr

pcount_r:
    test rdi, rdi               ; x == 0 ? (64비트 전체를 봄: edi만 보면 상위 비트를 놓침)
    je .zero
    push rbx                    ; 호출자의 rbx 보관, rsp가 16의 배수가 됨
    mov rbx, rdi
    and ebx, 1                  ; rbx = x & 1 (다음 호출 동안 살아 있어야 하는 값)
    shr rdi, 1                  ; rdi = x >> 1 (부호 없는 이동: sar이면 무한 재귀)
    call pcount_r               ; rax = pcount_r(x >> 1)
    add rax, rbx                ; rax += x & 1
    pop rbx                     ; 호출자의 rbx 복원
    ret
.zero:
    xor eax, eax                ; 반환값 0
    ret

call_incr:
    sub rsp, 24                 ; 스택 공간 확보: 24 + 복귀 주소 8 = 32 → call 직전 16의 배수
    mov [rsp+8], rdi            ; v1 = v (지역 변수를 스택 칸에: 주소를 넘겨야 하므로)
    lea rdi, [rsp+8]            ; rdi = &v1 (주소만 계산, 메모리는 읽지 않음)
                                ; rsi = d 는 이미 두 번째 인자 자리에 있음
    call incr                   ; rax = v2 = incr(&v1, d), v1 은 v + d 로 바뀜
    add rax, [rsp+8]            ; rax = v2 + v1 (바뀐 v1 을 스택에서 다시 읽음)
    add rsp, 24                 ; 확보한 공간 반납 → [rsp]가 다시 복귀 주소
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
