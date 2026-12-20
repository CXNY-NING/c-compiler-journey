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

	.comm	ticks,4,4
	.text
	.globl	tick
	.type	tick,@function
tick:
	pushq 	%rbp
	movq	%rsp,%rbp
	leaq	ticks(%rip), %r8
	movslq	(%r8), %r9
	addl	$1,(%r8)
	movq	$1,%r8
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
	subq	$32, %rsp
	movq	$4,%r8
	movl	%r8d, -8(%rbp)
	leaq	-8(%rbp), %r8
	movslq	(%r8), %r9
	addl	$1,(%r8)
	movq	%r9, %rdi
	call	printint
	leaq	-8(%rbp), %r8
	addl	$1,(%r8)
	movslq	(%r8), %r9
	movq	%r9, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	movq	$6,%r9
	subq	%r9,%r8
	notq	%r8
	movq	%r8, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	testq	%r8,%r8
	sete	%r8b
	movzbq	%r8b,%r8
	movq	%r8, %rdi
	call	printint
	movq	$2,%r8
	movq	$3,%r9
	movb	%r9b,%cl
	salq	%cl,%r8
	movq	$7,%r9
	movq	$3,%r10
	andq	%r10,%r9
	movq	$1,%r10
	xorq	%r10,%r9
	orq	%r9,%r8
	movq	%r8, %rdi
	call	printint
	movq	$13,%r8
	negq	%r8
	movq	$5,%r9
	movq	%r8,%rax
	cqo
	idivq	%r9
	movq	%rdx,%r8
	movq	%r8, %rdi
	call	printint
	movq	$0,%r8
	testq	%r8,%r8
	setne	%r8b
	movzbq	%r8b,%r8
	testq	%r8,%r8
	je	L3
	pushq	%r8
	subq	$8, %rsp
	call	tick
	addq	$8, %rsp
	popq	%r8
	movslq	%eax, %r9
	testq	%r9,%r9
	setne	%r9b
	movzbq	%r9b,%r9
	movq	%r9,%r8
L3:
	movq	%r8, %rdi
	call	printint
	movq	$1,%r8
	testq	%r8,%r8
	setne	%r8b
	movzbq	%r8b,%r8
	testq	%r8,%r8
	jne	L4
	pushq	%r8
	subq	$8, %rsp
	call	tick
	addq	$8, %rsp
	popq	%r8
	movslq	%eax, %r9
	testq	%r9,%r9
	setne	%r9b
	movzbq	%r9b,%r9
	movq	%r9,%r8
L4:
	movq	%r8, %rdi
	call	printint
	movq	$1,%r8
	testq	%r8,%r8
	setne	%r8b
	movzbq	%r8b,%r8
	testq	%r8,%r8
	je	L5
	pushq	%r8
	subq	$8, %rsp
	call	tick
	addq	$8, %rsp
	popq	%r8
	movslq	%eax, %r9
	testq	%r9,%r9
	setne	%r9b
	movzbq	%r9b,%r9
	movq	%r9,%r8
L5:
	movq	%r8, %rdi
	call	printint
	movslq	ticks(%rip), %r8
	movq	%r8, %rdi
	call	printint
	leaq	-16(%rbp), %r8
	movq	%r8, -24(%rbp)
	movq	$6,%r8
	movq	-24(%rbp), %r9
	movl	%r8d, (%r9)
	movq	$7,%r8
	leaq	-16(%rbp), %r9
	movq	$1,%r10
	imulq	$4,%r10
	addq	%r9,%r10
	movl	%r8d, (%r10)
	leaq	-24(%rbp), %r8
	movq	(%r8), %r9
	addq	$4,(%r8)
	movslq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	movq	-24(%rbp), %r8
	movslq	(%r8), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	testq	%r8,%r8
	je	L6
	movq	$99,%r8
	movq	%r8, %rdi
	call	printint
L6:
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L2
L2:
	movq	%rbp, %rsp
	popq	%rbp
	ret
