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

	.comm	value,4,4
	.text
	.globl	read_global
	.type	read_global,@function
read_global:
	pushq 	%rbp
	movq	%rsp,%rbp
	movslq	value(%rip), %r8
	movl	%r8d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
	.text
	.globl	main
	.type	main,@function
main:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$48, %rsp
	leaq	-16(%rbp), %r8
	movq	%r8, -32(%rbp)
	leaq	-32(%rbp), %r8
	movq	%r8, -40(%rbp)
	movq	$7,%r8
	negq	%r8
	movq	-40(%rbp), %r9
	movq	(%r9), %r9
	movl	%r8d, (%r9)
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	leaq	-24(%rbp), %r8
	movq	-40(%rbp), %r9
	movq	%r8, (%r9)
	movq	$19,%r8
	negq	%r8
	movq	-32(%rbp), %r9
	movl	%r8d, (%r9)
	movq	-32(%rbp), %r8
	movslq	(%r8), %r8
	movq	%r8, %rdi
	call	printint
	call	read_global
	movslq	%eax, %r8
	movq	%r8, %rdi
	call	printint
	movq	$250,%r8
	leaq	-8(%rbp), %r9
	movq	$0,%r10
	addq	%r9,%r10
	movb	%r8b, (%r10)
	movq	$11,%r8
	leaq	-8(%rbp), %r9
	movq	$1,%r10
	addq	%r9,%r10
	movb	%r8b, (%r10)
	leaq	-8(%rbp), %r8
	movq	$0,%r9
	addq	%r8,%r9
	movzbq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	leaq	-8(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movzbq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L2
L2:
	movq	%rbp, %rsp
	popq	%rbp
	ret
