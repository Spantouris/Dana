	.text
	.file	"a.ll"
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
	movb	$97, 15(%rsp)
	movl	$10202335, 20(%rsp)     # imm = 0x9BACDF
	movl	$2, 20(%rsp)
	movl	$4232, 16(%rsp)         # imm = 0x1088
	movl	20(%rsp), %eax
	cmpl	$4232, %eax             # imm = 0x1088
	jne	.LBB1_2
# BB#1:                                 # %ifcond
	movl	$2, 20(%rsp)
	jmp	.LBB1_3
.LBB1_2:                                # %elsecond
	movl	$3, 20(%rsp)
.LBB1_3:                                # %aftercond
	callq	readInteger
	movl	%eax, 20(%rsp)
	movl	%eax, %edi
	callq	writeInteger
	callq	readChar
	movb	%al, 15(%rsp)
	movzbl	15(%rsp), %edi
	callq	writeChar
	addq	$24, %rsp
	retq
.Lfunc_end1:
	.size	hello, .Lfunc_end1-hello
	.cfi_endproc


	.section	".note.GNU-stack","",@progbits
