/* GPLv2 (c) Airbus */
.section .stack, "aw", @nobits
.align 16
.space 0x2000

.text
.globl entry
.type  entry,"function"

entry:
        cli
        movl    $__kernel_start__, %esp
        pushl   $0
        popf
        xorl    %ebp, %ebp      /* fin de chaine pour stack_trace() */
        movl    %ebx, %eax
        call    start

halt:
        hlt
        jmp     halt
