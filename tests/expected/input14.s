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
	.globl	fac
	.type	fac,@function
fac:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$16, %rsp
	movl	%edi, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	$1,%r9
	cmpq	%r9,%r8
	jg	L2
	movq	$1,%r8
	movl	%r8d, %eax
	jmp	L1
L2:
	movslq	-8(%rbp), %r8
	movslq	-8(%rbp), %r9
	movq	$1,%r10
	subq	%r10,%r9
	pushq	%r9
	popq	%rdi
	pushq	%r8
	subq	$8, %rsp
	call	fac
	addq	$8, %rsp
	popq	%r8
	movslq	%eax, %r9
	imulq	%r8,%r9
	movl	%r9d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
	.text
	.globl	bump
	.type	bump,@function
bump:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$16, %rsp
	movb	%dil, -8(%rbp)
	movzbq	-8(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movb	%r9b, -8(%rbp)
	movzbq	-8(%rbp), %r8
	movzbl	%r8b, %eax
	jmp	L3
L3:
	movq	%rbp, %rsp
	popq	%rbp
	ret
	.text
	.globl	main
	.type	main,@function
main:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$16, %rsp
	movq	$5,%r8
	pushq	%r8
	popq	%rdi
	call	fac
	movslq	%eax, %r8
	movl	%r8d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$254,%r8
	pushq	%r8
	popq	%rdi
	call	bump
	movzbl	%al, %r8d
	movb	%r8b, -16(%rbp)
	movzbq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	jmp	L4
L4:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
