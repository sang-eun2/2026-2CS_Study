; NASM (Intel syntax): destination first; [address] means memory.
; void scalar_vector_mul_sum(float *a, float *b, float *result, float *sum);
; rdi=a, rsi=b, rdx=result, rcx=sum; each array has four floats.
; Do not modify a/b. Overwrite result[0..3] and *sum (do not add to old *sum).
; Keep the labels/loop. Replace each ud2 with the missing instruction(s).
section .text
global scalar_vector_mul_sum
scalar_vector_mul_sum:
    xor r8d, r8d                 ; i = 0
    xorps xmm3, xmm3             ; sum = +0.0
.loop:
    cmp r8d, 4
    jge .done
    movss xmm0, [rdi + r8*4]     ; TODO 1: xmm0 = a[i] (주소 = a + 4*i, float 4바이트)
    movss xmm1, [rsi + r8*4]     ;         xmm1 = b[i]
    mulss xmm0, xmm1
    movss [rdx + r8*4], xmm0     ; TODO 2: result[i] = a[i]*b[i] (4바이트 저장)
    addss xmm3, xmm0
    inc r8d
    jmp .loop
.done:
    movss [rcx], xmm3            ; TODO 3: *sum = xmm3의 하위 float 하나 (4바이트만, 누적 아님)
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
