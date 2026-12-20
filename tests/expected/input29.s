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

	.comm	boxes,48,8
	.text
	.globl	main
	.type	main,@function
main:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$16, %rsp
	movq	$82,%r8
	leaq	boxes(%rip), %r9
	movq	$0,%r10
	imulq	$24,%r10
	addq	%r9,%r10
	movb	%r8b, (%r10)
	movq	$3000000001,%r8
	leaq	boxes(%rip), %r9
	movq	$0,%r10
	imulq	$24,%r10
	addq	%r9,%r10
	addq	$8,%r10
	movq	%r8, (%r10)
	movq	$42,%r8
	negq	%r8
	leaq	boxes(%rip), %r9
	movq	$1,%r10
	imulq	$24,%r10
	addq	%r9,%r10
	addq	$16,%r10
	movq	$1,%r9
	imulq	$4,%r9
	addq	%r10,%r9
	movl	%r8d, (%r9)
	movq	$258,%r8
	leaq	-8(%rbp), %r9
	movl	%r8d, (%r9)
	leaq	boxes(%rip), %r8
	pushq	%r8
	leaq	-8(%rbp), %r8
	pushq	%r8
	popq	%rsi
	popq	%rdi
	call	check_layout
	movslq	%eax, %r8
	movq	%r8, %rdi
	call	printint
	leaq	boxes(%rip), %r8
	movq	$1,%r9
	imulq	$24,%r9
	addq	%r8,%r9
	addq	$8,%r9
	movq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	leaq	boxes(%rip), %r8
	movq	$1,%r9
	imulq	$24,%r9
	addq	%r8,%r9
	addq	$16,%r9
	movq	$0,%r8
	imulq	$4,%r8
	addq	%r9,%r8
	movslq	(%r8), %r8
	movq	%r8, %rdi
	call	printint
	leaq	-8(%rbp), %r8
	movzbq	(%r8), %r8
	movq	%r8, %rdi
	call	printint
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
