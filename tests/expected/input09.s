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
	movq	$2,%r8
	movl	%r8d, -16(%rbp)
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	addq	%r8,%r9
	movq	%r9, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
