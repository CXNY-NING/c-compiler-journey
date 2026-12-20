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
	.globl	main
	.type	main,@function
main:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$48, %rsp
	movq	$18,%r8
	movb	%r8b, -8(%rbp)
	leaq	-8(%rbp), %r8
	movq	%r8, -16(%rbp)
	movq	-16(%rbp), %r8
	movzbq	(%r8), %r8
	movb	%r8b, -24(%rbp)
	movzbq	-24(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$12,%r8
	movl	%r8d, -32(%rbp)
	leaq	-32(%rbp), %r8
	movq	%r8, -40(%rbp)
	movq	-40(%rbp), %r8
	movslq	(%r8), %r8
	movl	%r8d, -48(%rbp)
	movslq	-48(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	jmp	L1
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
