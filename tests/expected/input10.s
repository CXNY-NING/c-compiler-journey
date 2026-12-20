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
	movq	$1,%r8
	movl	%r8d, -8(%rbp)
	movq	$2,%r8
	movl	%r8d, -16(%rbp)
	movq	$3,%r8
	movl	%r8d, -24(%rbp)
	movq	$4,%r8
	movl	%r8d, -32(%rbp)
	movslq	-16(%rbp), %r8
	movslq	-24(%rbp), %r9
	movslq	-32(%rbp), %r10
	imulq	%r9,%r10
	addq	%r8,%r10
	movq	$4,%r8
	movq	$2,%r9
	movq	%r8,%rax
	cqo
	idivq	%r9
	movq	%rax,%r8
	subq	%r8,%r10
	movl	%r10d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
