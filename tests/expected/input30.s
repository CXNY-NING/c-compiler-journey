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
	movq	$0,%r8
	movl	%r8d, -8(%rbp)
	movq	$0,%r8
	movl	%r8d, -16(%rbp)
	movq	$4,%r8
	movq	$4,%r9
	cmpq	%r9,%r8
	je	L3
	jmp	L4
L3:
L5:
	movslq	-8(%rbp), %r8
	movq	$3,%r9
	cmpq	%r9,%r8
	jge	L6
	leaq	-8(%rbp), %r8
	movslq	(%r8), %r9
	addl	$1,(%r8)
	movslq	-8(%rbp), %r8
	movq	$1,%r9
	cmpq	%r9,%r8
	je	L8
	movq	$2,%r9
	cmpq	%r9,%r8
	je	L9
	jmp	L10
L8:
	jmp	L5
L9:
	movslq	-16(%rbp), %r8
	movq	$20,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	jmp	L7
L10:
	movslq	-16(%rbp), %r8
	movq	$30,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
L7:
	movslq	-16(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	movslq	-8(%rbp), %r8
	movq	$3,%r9
	cmpq	%r9,%r8
	jne	L11
	jmp	L6
L11:
	jmp	L5
L6:
	movslq	-16(%rbp), %r8
	movq	$100,%r9
	addq	%r8,%r9
	movl	%r9d, -16(%rbp)
	jmp	L2
L4:
	movq	$999,%r8
	movl	%r8d, -16(%rbp)
L2:
	movslq	-16(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	$3,%r8
	negq	%r8
	movq	$-3,%r9
	cmpq	%r9,%r8
	je	L13
	jmp	L14
L13:
	movq	$3,%r8
	movq	%r8, %rdi
	call	printint
	jmp	L12
L14:
	movq	$404,%r8
	movq	%r8, %rdi
	call	printint
L12:
	movq	$0,%r8
	movl	%r8d, %eax
	jmp	L1
L1:
	movq	%rbp, %rsp
	popq	%rbp
	ret
