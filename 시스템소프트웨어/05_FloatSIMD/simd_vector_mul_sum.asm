; Same four pointer arguments as scalar_vector_mul_sum.
; AVX required. Use XMM (128 bits = four floats), not YMM (eight floats).
; a/b/result are valid float addresses, but NOT necessarily 16-byte aligned.
section .text
global simd_vector_mul_sum
simd_vector_mul_sum:
    vmovups xmm0, [rdi]
    vmovups xmm1, [rsi]
    vmulps xmm2, xmm0, xmm1
    vmovups [rdx], xmm2          ; TODO 1: result[0..3] = [p0,p1,p2,p3] (16바이트, 정렬 불필요)
    vhaddps xmm3, xmm2, xmm2     ; TODO 2: 첫 수평 합 xmm3 = [p0+p1, p2+p3, p0+p1, p2+p3]
    vhaddps xmm3, xmm3, xmm3     ;         둘째 수평 합 xmm3 = [s, s, s, s], s = (p0+p1)+(p2+p3)
    vmovss [rcx], xmm3           ; TODO 3: *sum = 하위 float 하나만 (4바이트)
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
