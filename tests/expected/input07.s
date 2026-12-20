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
	movq	$3,%r8
	movl	%r8d, -16(%rbp)
	movq	$5,%r8
	movl	%r8d, -8(%rbp)
L2:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jle	L3
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	movq	$1,%r9
	subq	%r9,%r8
	movl	%r8d, -8(%rbp)
	jmp	L2
L3:
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
