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
	subq	$16, %rsp
	movq	$1,%r8
	movl	%r8d, -8(%rbp)
L2:
	movslq	-8(%rbp), %r8
	movq	$4,%r9
	cmpq	%r9,%r8
	jge	L3
	movq	$1,%r8
	movl	%r8d, -16(%rbp)
L4:
	movslq	-8(%rbp), %r8
	movq	$10,%r9
	imulq	%r8,%r9
	movslq	-16(%rbp), %r8
	addq	%r9,%r8
	movq	%r8, %rdi
	call	printint
	movslq	-16(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	movslq	-16(%rbp), %r8
	movq	$3,%r9
	cmpq	%r9,%r8
	jl	L4
	movslq	-8(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -8(%rbp)
	jmp	L2
L3:
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
