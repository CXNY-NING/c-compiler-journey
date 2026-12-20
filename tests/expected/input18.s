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
	movq	$2147483647,%r8
	movl	%r8d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	$1,%r9
	addq	%r8,%r9
	movl	%r9d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	%r8, %rdi
	call	printint
	jmp	L1
L1:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
