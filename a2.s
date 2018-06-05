	.text
	.file	"a2.ll"
	.globl	main
	.align	16, 0x90
	.type	main,@function
main:                                   # @main
	.cfi_startproc
# BB#0:                                 # %entry
	pushq	%rax
.Ltmp0:
	.cfi_def_cfa_offset 16
	callq	hello
	popq	%rax
	retq
.Lfunc_end0:
	.size	main, .Lfunc_end0-main
	.cfi_endproc

	.globl	hello
	.align	16, 0x90
	.type	hello,@function
hello:                                  # @hello
	.cfi_startproc
# BB#0:                                 # %entry
	subq	$24, %rsp
.Ltmp1:
	.cfi_def_cfa_offset 32
	movl	$2, 20(%rsp)
	movl	$3, 16(%rsp)
	leaq	20(%rsp), %rdi
	movl	$3, %esi
	callq	kapa
	movl	%eax, 12(%rsp)
	movl	20(%rsp), %edi
	callq	writeInteger
	movl	16(%rsp), %edi
	callq	writeInteger
	addq	$24, %rsp
	retq
.Lfunc_end1:
	.size	hello, .Lfunc_end1-hello
	.cfi_endproc

	.globl	kapa
	.align	16, 0x90
	.type	kapa,@function
kapa:                                   # @kapa
	.cfi_startproc
# BB#0:                                 # %entry
	pushq	%rbx
.Ltmp2:
	.cfi_def_cfa_offset 16
	subq	$16, %rsp
.Ltmp3:
	.cfi_def_cfa_offset 32
.Ltmp4:
	.cfi_offset %rbx, -16
	movq	%rdi, %rbx
	movl	%esi, 12(%rsp)
	movl	(%rbx), %edi
	callq	writeInteger
	movl	12(%rsp), %edi
	callq	writeInteger
	movl	$5, (%rbx)
	movl	$10, 12(%rsp)
	movl	$1, %eax
	addq	$16, %rsp
	popq	%rbx
	retq
.Lfunc_end2:
	.size	kapa, .Lfunc_end2-kapa
	.cfi_endproc


	.section	".note.GNU-stack","",@progbits
