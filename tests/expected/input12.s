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
	movq	$20,%r8
	movb	%r8b, -16(%rbp)
	movzbq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$10,%r8
	movl	%r8d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$1,%r8
	movl	%r8d, -8(%rbp)
L2:
	movslq	-8(%rbp), %r8
	movq	$5,%r9
	cmpq	%r9,%r8
	jg	L3
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -8(%rbp)
	jmp	L2
L3:
	movq	$253,%r8
	movb	%r8b, -16(%rbp)
L4:
	movzbq	-16(%rbp), %r8
	movq	$2,%r9
	cmpq	%r9,%r8
	je	L5
	movzbq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movzbq	-16(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movb	%r9b, -16(%rbp)
	jmp	L4
L5:
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
