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

	.comm	global,4,4
	.comm	another,4,4
	.comm	values,32,8
	.comm	letters,3,1
	.text
	.globl	main
	.type	main,@function
main:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$48, %rsp
	movq	$5,%r8
	movl	%r8d, another(%rip)
	movslq	another(%rip), %r8
	movl	%r8d, global(%rip)
	leaq	-16(%rbp), %r8
	movq	%r8, -24(%rbp)
	movslq	global(%rip), %r8
	movq	$4,%r9
	addq	%r8,%r9
	movq	-24(%rbp), %r8
	movq	$1,%r10
	imulq	$4,%r10
	addq	%r8,%r10
	movl	%r9d, (%r10)
	leaq	values(%rip), %r8
	movq	%r8, -32(%rbp)
	movq	$3000000000,%r8
	movq	-32(%rbp), %r9
	movq	$2,%r10
	imulq	$8,%r10
	addq	%r9,%r10
	movq	%r8, (%r10)
	leaq	-16(%rbp), %r8
	movq	$1,%r9
	imulq	$4,%r9
	addq	%r8,%r9
	movslq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	.pushsection	.rodata
.Lcwj_str2:
	.byte	37
	.byte	108
	.byte	100
	.byte	10
	.byte	0
	.popsection
	leaq	.Lcwj_str2(%rip), %r8
	pushq	%r8
	leaq	values(%rip), %r8
	movq	$2,%r9
	imulq	$8,%r9
	addq	%r8,%r9
	movq	(%r9), %r9
	pushq	%r9
	movq	8(%rsp), %rdi
	movq	0(%rsp), %rsi
	xorl	%eax, %eax
	call	printf
	addq	$16, %rsp
	movslq	%eax, %r8
	movq	-32(%rbp), %r8
	movq	$3,%r9
	imulq	$8,%r9
	addq	%r8,%r9
	movq	-32(%rbp), %r8
	subq	%r8,%r9
	movq	$8,%r8
	movq	%r9,%rax
	cqo
	idivq	%r8
	movq	%rax,%r9
	movq	%r9, %rdi
	call	printint
	movq	$81,%r8
	leaq	letters(%rip), %r9
	movq	$1,%r10
	addq	%r9,%r10
	movb	%r8b, (%r10)
	leaq	letters(%rip), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movzbq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	.pushsection	.rodata
.Lcwj_str3:
	.byte	65
	.byte	10
	.byte	66
	.byte	0
	.byte	67
	.byte	0
	.popsection
	leaq	.Lcwj_str3(%rip), %r8
	movq	%r8, -40(%rbp)
	movq	-40(%rbp), %r8
	movq	$0,%r9
	addq	%r8,%r9
	movzbq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	movq	-40(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movzbq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	movq	-40(%rbp), %r8
	movq	$3,%r9
	addq	%r8,%r9
	movzbq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	movq	-40(%rbp), %r8
	movq	$4,%r9
	addq	%r8,%r9
	movzbq	(%r9), %r9
	movq	%r9, %rdi
	call	printint
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
