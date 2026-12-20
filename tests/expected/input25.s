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

	.comm	table,48,8
	.text
	.globl	main
	.type	main,@function
main:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$80, %rsp
	leaq	-24(%rbp), %r8
	movq	%r8, -32(%rbp)
	movq	$82,%r8
	leaq	-24(%rbp), %r9
	movb	%r8b, (%r9)
	movq	$41,%r8
	movq	-32(%rbp), %r9
	addq	$8,%r9
	movq	%r8, (%r9)
	movq	$9,%r8
	movq	-32(%rbp), %r9
	addq	$16,%r9
	movq	$1,%r10
	imulq	$4,%r10
	addq	%r9,%r10
	movl	%r8d, (%r10)
	movq	-32(%rbp), %r8
	addq	$8,%r8
	movq	(%r8), %r8
	movq	$1,%r9
	addq	%r8,%r9
	leaq	table(%rip), %r8
	movq	$1,%r10
	imulq	$24,%r10
	addq	%r8,%r10
	addq	$8,%r10
	movq	%r9, (%r10)
	leaq	-64(%rbp), %r8
	leaq	-48(%rbp), %r9
	movq	%r8, (%r9)
	movq	$7,%r8
	leaq	-48(%rbp), %r9
	movq	(%r9), %r9
	addq	$8,%r9
	movl	%r8d, (%r9)
	movq	$258,%r8
	leaq	-72(%rbp), %r9
	movl	%r8d, (%r9)
	leaq	-72(%rbp), %r8
	movzbq	(%r8), %r8
	movl	%r8d, -80(%rbp)
	movq	-32(%rbp), %r8
	movzbq	(%r8), %r8
	movq	%r8, %rdi
	call	printint
	leaq	table(%rip), %r8
	movq	$1,%r9
	imulq	$24,%r9
	addq	%r8,%r9
	addq	$8,%r9
	movq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	leaq	-24(%rbp), %r8
	addq	$16,%r8
	movq	$1,%r9
	imulq	$4,%r9
	addq	%r8,%r9
	movslq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	leaq	-64(%rbp), %r8
	addq	$8,%r8
	movslq	(%r8), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-80(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
