	.file	"reference.c"
	.intel_syntax noprefix
	.text
	.globl	pcount_r
	.type	pcount_r, @function
pcount_r:
	endbr64
	test	rdi, rdi
	jne	.L8
	mov	eax, 0
	ret
.L8:
	push	rbx
	mov	rbx, rdi
	and	ebx, 1
	shr	rdi
	call	pcount_r
	add	rax, rbx
	pop	rbx
	ret
	.size	pcount_r, .-pcount_r
	.globl	call_incr
	.type	call_incr, @function
call_incr:
	endbr64
	sub	rsp, 24
	mov	QWORD PTR 8[rsp], rdi
	lea	rdi, 8[rsp]
	call	incr@PLT
	add	rax, QWORD PTR 8[rsp]
	add	rsp, 24
	ret
	.size	call_incr, .-call_incr
	.ident	"GCC: (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0"
	.section	.note.GNU-stack,"",@progbits
	.section	.note.gnu.property,"a"
	.align 8
	.long	1f - 0f
	.long	4f - 1f
	.long	5
0:
	.string	"GNU"
1:
	.align 8
	.long	0xc0000002
	.long	3f - 2f
2:
	.long	0x3
3:
	.align 8
4:
