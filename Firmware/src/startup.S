    .section .init, "ax", @progbits
    .globl _start
    .type _start, @function
_start:
    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop
    la sp, _estack

    /* .data を Flash から RAM へコピー */
    la a0, _sidata
    la a1, _sdata
    la a2, _edata
1:  bgeu a1, a2, 2f
    lw t0, 0(a0)
    sw t0, 0(a1)
    addi a0, a0, 4
    addi a1, a1, 4
    j 1b
2:
    /* .bss をゼロクリア */
    la a1, _sbss
    la a2, _ebss
3:  bgeu a1, a2, 4f
    sw zero, 0(a1)
    addi a1, a1, 4
    j 3b
4:
    /* 割り込みは未使用。例外/割り込みは trap_handler で停止 */
    la t0, trap_handler
    csrw mtvec, t0

    /* 静的コンストラクタ */
    la s0, __init_array_start
    la s1, __init_array_end
5:  bgeu s0, s1, 6f
    lw t0, 0(s0)
    jalr t0
    addi s0, s0, 4
    j 5b
6:
    li a0, 0
    li a1, 0
    call main
7:  j 7b

    .balign 4
    .globl trap_handler
trap_handler:
    j trap_handler
