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
	.globl	show
	.type	show,@function
show:
	pushq 	%rbp
	movq	%rsp,%rbp
	subq	$16, %rsp
	movl	%edi, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	jmp	L2
L2:
	movl	$0, %eax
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
	movq	$3,%r8
	pushq	%r8
	movq	$4,%r8
	pushq	%r8
	popq	%rsi
	popq	%rdi
	call	add
	movslq	%eax, %r8
	movl	%r8d, -8(%rbp)
	movslq	-8(%rbp), %r8
	pushq	%r8
	popq	%rdi
	call	show
	movq	%rax, %r8
	movslq	-8(%rbp), %r8
	pushq	%r8
	movq	$10,%r8
	pushq	%r8
	popq	%rsi
	popq	%rdi
	call	add
	movslq	%eax, %r8
	pushq	%r8
	popq	%rdi
	call	show
	movq	%rax, %r8
	jmp	L3
L3:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
