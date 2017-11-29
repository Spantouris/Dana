	.text
	.file	"a.ll"
	.globl	main
	.align	16, 0x90
	.type	main,@function
main:                                   # @main
	.cfi_startproc
# BB#0:                                 # %entry
	pushq	%rbx
.Ltmp0:
	.cfi_def_cfa_offset 16
.Ltmp1:
	.cfi_offset %rbx, -16
	movl	$1, .Lvars+4(%rip)
	movl	$1, %edi
	callq	writeInteger
	movl	$.Lnl, %edi
	callq	writeString
	movl	$11, %ebx
	jmp	.LBB0_1
	.align	16, 0x90
.LBB0_2:                                # %inside
                                        #   in Loop: Header=BB0_1 Depth=1
	movl	.Lvars+4(%rip), %edi
	addl	.Lvars(%rip), %edi
	movl	%edi, .Lvars+8(%rip)
	callq	writeInteger
	movl	$.Lnl, %edi
	callq	writeString
	movl	.Lvars+4(%rip), %eax
	movl	%eax, .Lvars(%rip)
	movl	.Lvars+8(%rip), %eax
	movl	%eax, .Lvars+4(%rip)
.LBB0_1:                                # %loop
                                        # =>This Inner Loop Header: Depth=1
	decl	%ebx
	jg	.LBB0_2
# BB#3:                                 # %after
	xorl	%eax, %eax
	popq	%rbx
	retq
.Lfunc_end0:
	.size	main, .Lfunc_end0-main
	.cfi_endproc

	.type	.Lvars,@object          # @vars
	.local	.Lvars
	.comm	.Lvars,104,16
	.type	.Lnl,@object            # @nl
	.section	.rodata,"a",@progbits
.Lnl:
	.asciz	"\n"
	.size	.Lnl, 2


	.section	".note.GNU-stack","",@progbits
