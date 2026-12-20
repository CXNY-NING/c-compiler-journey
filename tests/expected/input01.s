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
	movq	$5,%r8
	movl	%r8d, -8(%rbp)
	movq	$2,%r8
	movq	$3,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	movq	$1,%r10
	addq	%r9,%r10
	cmpq	%r10,%r8
	jle	L2
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	addq	%r8,%r9
	movq	%r9, %rdi
	call	printint
	jmp	L3
L2:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	subq	%r9,%r8
	movq	%r8, %rdi
	call	printint
L3:
	movq	$0,%r8
	movl	%r8d, -16(%rbp)
	movq	$7,%r8
	movl	%r8d, -8(%rbp)
L4:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jle	L5
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-16(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	jmp	L4
L5:
	movq	$7,%r8
	movl	%r8d, -8(%rbp)
	movq	$0,%r8
	movl	%r8d, -16(%rbp)
L6:
	movslq	-16(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jl	L6
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
