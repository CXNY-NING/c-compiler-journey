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
	subq	$32, %rsp
	movq	$0,%r8
	movl	%r8d, -24(%rbp)
	movq	$0,%r8
	movl	%r8d, -8(%rbp)
L2:
	movslq	-8(%rbp), %r8
	movq	$5,%r9
	cmpq	%r9,%r8
	jge	L3
	movslq	-8(%rbp), %r8
	movq	$0,%r9
	cmpq	%r9,%r8
	je	L5
	movq	$1,%r9
	cmpq	%r9,%r8
	je	L6
	movq	$2,%r9
	cmpq	%r9,%r8
	je	L7
	movq	$3,%r9
	cmpq	%r9,%r8
	je	L8
	jmp	L9
L5:
	jmp	L10
L6:
	movslq	-24(%rbp), %r8
	movq	$10,%r9
	addq	%r8,%r9
	movl	%r9d, -24(%rbp)
	jmp	L4
L7:
	movslq	-24(%rbp), %r8
	movq	$20,%r9
	addq	%r8,%r9
	movl	%r9d, -24(%rbp)
L8:
	movslq	-24(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -24(%rbp)
	jmp	L4
L9:
	movslq	-24(%rbp), %r8
	movq	$100,%r9
	addq	%r8,%r9
	movl	%r9d, -24(%rbp)
L4:
	movslq	-24(%rbp), %r8
	movq	$2,%r9
	addq	%r8,%r9
	movl	%r9d, -24(%rbp)
L10:
	leaq	-8(%rbp), %r8
	movslq	(%r8), %r9
	addl	$1,(%r8)
	jmp	L2
L3:
	movslq	-24(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	leaq	-8(%rbp), %r8
	movslq	(%r8), %r9
	addl	$1,(%r8)
	movq	$5,%r8
	cmpq	%r8,%r9
	je	L13
	jmp	L12
L12:
	movq	$8,%r8
	movq	%r8, %rdi
	call	printint
	jmp	L11
L13:
	movq	$5,%r8
	movq	%r8, %rdi
	call	printint
L11:
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$0,%r8
	movl	%r8d, -16(%rbp)
L14:
	leaq	-16(%rbp), %r8
	movslq	(%r8), %r9
	addl	$1,(%r8)
	movslq	-16(%rbp), %r8
	movq	$3,%r9
	cmpq	%r9,%r8
	jge	L15
	jmp	L16
L15:
	movslq	-24(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -24(%rbp)
	movslq	-16(%rbp), %r8
	movq	$4,%r9
	cmpq	%r9,%r8
	jne	L17
	jmp	L18
L17:
L16:
	movslq	-16(%rbp), %r8
	movq	$8,%r9
	cmpq	%r9,%r8
	jl	L14
L18:
	movslq	-24(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
L19:
	movslq	-16(%rbp), %r8
	movq	$0,%r9
	cmpq	%r9,%r8
	jle	L20
	leaq	-16(%rbp), %r8
	movslq	(%r8), %r9
	addl	$-1,(%r8)
	movslq	-16(%rbp), %r8
	movq	$2,%r9
	cmpq	%r9,%r8
	jne	L21
	jmp	L20
L21:
	jmp	L19
L20:
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-16(%rbp), %r8
	movq	$10,%r9
	cmpq	%r9,%r8
	je	L23
	jmp	L22
L23:
	movq	$404,%r8
	movq	%r8, %rdi
	call	printint
L22:
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
