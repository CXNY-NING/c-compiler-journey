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
	movq	$0,%r8
	movl	%r8d, -16(%rbp)
	movq	$0,%r8
	movl	%r8d, -8(%rbp)
L2:
	movslq	-8(%rbp), %r8
	movq	$3,%r9
	cmpq	%r9,%r8
	jge	L3
	movslq	-16(%rbp), %r8
	movq	$6,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	leaq	-8(%rbp), %r8
	movslq	(%r8), %r9
	addl	$1,(%r8)
	jmp	L2
L3:
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
