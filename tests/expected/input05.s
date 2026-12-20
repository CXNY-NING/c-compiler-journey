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
	movq	$1,%r8
	movl	%r8d, -8(%rbp)
	movq	$2,%r8
	movl	%r8d, -16(%rbp)
	movslq	-8(%rbp), %r8
	movslq	-16(%rbp), %r9
	cmpq	%r9,%r8
	jge	L2
	movslq	-8(%rbp), %r8
	movq	$1,%r9
	cmpq	%r9,%r8
	jne	L4
	movq	$1,%r8
	movq	%r8, %rdi
	call	printint
	jmp	L5
L4:
	movq	$2,%r8
	movq	%r8, %rdi
	call	printint
L5:
	jmp	L3
L2:
	movq	$3,%r8
	movq	%r8, %rdi
	call	printint
L3:
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
