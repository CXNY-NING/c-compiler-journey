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
	movl	%r8d, -8(%rbp)
	movq	$5,%r8
	movl	%r8d, -16(%rbp)
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jge	L2
	movq	$1,%r8
	movq	%r8, %rdi
	call	printint
L2:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jle	L3
	movq	$2,%r8
	movq	%r8, %rdi
	call	printint
L3:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jg	L4
	movq	$3,%r8
	movq	%r8, %rdi
	call	printint
L4:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jl	L5
	movq	$4,%r8
	movq	%r8, %rdi
	call	printint
L5:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jne	L6
	movq	$5,%r8
	movq	%r8, %rdi
	call	printint
L6:
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	je	L7
	movq	$6,%r8
	movq	%r8, %rdi
	call	printint
L7:
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
