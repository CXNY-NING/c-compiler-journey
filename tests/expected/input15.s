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
	.globl	empty
	.type	empty,@function
empty:
	pushq 	%rbp
	movq	%rsp,%rbp
L1:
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
	movq	$1,%r8
	movl	%r8d, -8(%rbp)
	movslq	-8(%rbp), %r8
	movq	$2,%r9
	cmpq	%r9,%r8
	jge	L3
L3:
L4:
	movslq	-8(%rbp), %r8
	movq	$0,%r9
	cmpq	%r9,%r8
	jge	L5
	jmp	L4
L5:
	call	empty
	movq	%rax, %r8
	jmp	L2
L2:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
