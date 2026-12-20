	.section	.note.GNU-stack,"",@progbits
	.text
.LC0:
	.string	"%d\n"
printint:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$16, %rsp
	movl	%edi, -4(%rbp)
	movl	-4(%rbp), %eax
	movl	%eax, %esi
	leaq	.LC0(%rip), %rdi
	movl	$0, %eax
	call	printf@PLT
	nop
	leave
	ret

	.text
	.globl	add
	.type	add,@function
add:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$16, %rsp
	movl	%edi, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	$10,%r9
	addq	%r8,%r9
	movl	%r9d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
	.text
	.globl	main
	.type	main,@function
main:
	pushq 	%rbp
	movq	%rsp,%rbp
	movq	$100,%r8
	movq	$1,%r9
	pushq	%r9
	movq	$2,%r9
	pushq	%r9
	movq	$3,%r9
	pushq	%r9
	movq	$4,%r9
	pushq	%r9
	movq	$5,%r9
	pushq	%r9
	popq	%rdi
	pushq	%r8
	subq	$8, %rsp
	call	add
	addq	$8, %rsp
	popq	%r8
	movslq	%eax, %r9
	pushq	%r9
	movq	$6,%r9
	pushq	%r9
	movq	$7,%r9
	pushq	%r9
	movq	$8,%r9
	pushq	%r9
	popq	%rdi
	pushq	%r8
	call	add
	popq	%r8
	movslq	%eax, %r9
	pushq	%r9
	subq	$32, %rsp
	movq	%r8, 16(%rsp)
	movq	40(%rsp), %rax
	movq	%rax, 0(%rsp)
	movq	32(%rsp), %rax
	movq	%rax, 8(%rsp)
	movq	88(%rsp), %rdi
	movq	80(%rsp), %rsi
	movq	72(%rsp), %rdx
	movq	64(%rsp), %rcx
	movq	56(%rsp), %r8
	movq	48(%rsp), %r9
	call	wide
	movq	16(%rsp), %r8
	addq	$96, %rsp
	movslq	%eax, %r9
	addq	%r8,%r9
	movq	%r9, %rdi
	call	printint
	.pushsection	.rodata
.Lcwj_str3:
	.byte	37
	.byte	100
	.byte	32
	.byte	37
	.byte	100
	.byte	32
	.byte	37
	.byte	100
	.byte	32
	.byte	37
	.byte	100
	.byte	32
	.byte	37
	.byte	100
	.byte	32
	.byte	37
	.byte	100
	.byte	32
	.byte	37
	.byte	100
	.byte	10
	.byte	0
	.popsection
	leaq	.Lcwj_str3(%rip), %r8
	pushq	%r8
	movq	$1,%r8
	pushq	%r8
	movq	$2,%r8
	pushq	%r8
	movq	$3,%r8
	pushq	%r8
	movq	$4,%r8
	pushq	%r8
	movq	$5,%r8
	pushq	%r8
	movq	$6,%r8
	pushq	%r8
	movq	$7,%r8
	pushq	%r8
	subq	$16, %rsp
	movq	24(%rsp), %rax
	movq	%rax, 0(%rsp)
	movq	16(%rsp), %rax
	movq	%rax, 8(%rsp)
	movq	72(%rsp), %rdi
	movq	64(%rsp), %rsi
	movq	56(%rsp), %rdx
	movq	48(%rsp), %rcx
	movq	40(%rsp), %r8
	movq	32(%rsp), %r9
	xorl	%eax, %eax
	call	printf
	addq	$80, %rsp
	movslq	%eax, %r8
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L2
L2:
	movq	%rbp, %rsp
	popq	%rbp
	ret
	.text
	.globl	wide
	.type	wide,@function
wide:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$64, %rsp
	movl	%edi, -8(%rbp)
	movl	%esi, -16(%rbp)
	movl	%edx, -24(%rbp)
	movl	%ecx, -32(%rbp)
	movl	%r8d, -40(%rbp)
	movl	%r9d, -48(%rbp)
	movq	16(%rbp), %rax
	movl	%eax, -56(%rbp)
	movq	24(%rbp), %rax
	movl	%eax, -64(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-24(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-32(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-40(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-48(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-56(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-64(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-56(%rbp), %r8
	movslq	-64(%rbp), %r9
	addq	%r8,%r9
	movl	%r9d, %eax
	jmp	L4
L4:
	movq	%rbp, %rsp
	popq	%rbp
	ret
