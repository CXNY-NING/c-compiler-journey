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
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	movq	-8(%rbp), %r8
	movq	-16(%rbp), %r9
	addq	%r8,%r9
	movq	%r9, %rax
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
	subq	$16, %rsp
	movq	$100,%r8
	movq	%r8, -8(%rbp)
	movq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	movq	-8(%rbp), %r8
	pushq	%r8
	movq	$23,%r8
	pushq	%r8
	popq	%rsi
	popq	%rdi
	call	add
	movq	%rax, %r8
	movq	%r8, %rdi
	call	printint
	jmp	L2
L2:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
