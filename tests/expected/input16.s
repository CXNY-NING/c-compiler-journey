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
	.globl	add
	.type	add,@function
add:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$16, %rsp
	movl	%edi, -8(%rbp)
	movl	%esi, -16(%rbp)
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	addq	%r8,%r9
	movl	%r9d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
	.text
	.globl	sum3
	.type	sum3,@function
sum3:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$32, %rsp
	movl	%edi, -8(%rbp)
	movl	%esi, -16(%rbp)
	movl	%edx, -24(%rbp)
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	addq	%r8,%r9
	movslq	-24(%rbp), %r8
	addq	%r9,%r8
	movl	%r8d, %eax
	jmp	L2
L2:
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
	movq	$1,%r8
	movq	$2,%r9
	pushq	%r9
	movq	$3,%r9
	pushq	%r9
	popq	%rsi
	popq	%rdi
	pushq	%r8
	subq	$8, %rsp
	call	add
	addq	$8, %rsp
	popq	%r8
	movslq	%eax, %r9
	addq	%r8,%r9
	movl	%r9d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$1,%r8
	movq	$2,%r9
	pushq	%r9
	movq	$3,%r9
	pushq	%r9
	popq	%rsi
	popq	%rdi
	pushq	%r8
	subq	$8, %rsp
	call	add
	addq	$8, %rsp
	popq	%r8
	movslq	%eax, %r9
	movq	$4,%r10
	pushq	%r10
	movq	$5,%r10
	pushq	%r10
	popq	%rsi
	popq	%rdi
	pushq	%r8
	pushq	%r9
	call	add
	popq	%r9
	popq	%r8
	movslq	%eax, %r10
	imulq	%r9,%r10
	addq	%r8,%r10
	movl	%r10d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$1,%r8
	pushq	%r8
	movq	$2,%r8
	pushq	%r8
	movq	$3,%r8
	pushq	%r8
	popq	%rsi
	popq	%rdi
	subq	$8, %rsp
	call	add
	addq	$8, %rsp
	movslq	%eax, %r8
	pushq	%r8
	movq	$4,%r8
	pushq	%r8
	movq	$5,%r8
	pushq	%r8
	popq	%rsi
	popq	%rdi
	call	add
	movslq	%eax, %r8
	pushq	%r8
	popq	%rdx
	popq	%rsi
	popq	%rdi
	call	sum3
	movslq	%eax, %r8
	movl	%r8d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	jmp	L3
L3:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
