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
	subq	$32, %rsp
	movq	$7,%r8
	movl	%r8d, -8(%rbp)
	leaq	-8(%rbp), %r8
	movq	%r8, -16(%rbp)
	leaq	-16(%rbp), %r8
	movq	%r8, -24(%rbp)
	movq	-24(%rbp), %r8
	movq	(%r8), %r8
	movslq	(%r8), %r8
	movq	%r8, %rdi
	call	printint
	jmp	L1
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
