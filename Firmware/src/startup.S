    .section .init, "ax", @progbits
    .globl _start
    .type _start, @function

    /* ベクタテーブル (mtvec = 0x0 | 3: 絶対アドレス方式)。
       エントリ 0 はリセット時に実行される命令、1〜31 は各割り込みのハンドラアドレス。
       IRQ 番号は CH32V30x の割り込みベクタ表に従う (DMA1_Channel5 = 31、USBHS = 85) */
_start:
    .option push
    .option norvc
    j reset_handler
    .option pop
    .rept 30
    .word trap_handler
    .endr
    .word DMA1_Channel5_IRQHandler
    .rept 53
    .word trap_handler
    .endr
    .word USBHS_IRQHandler

    .weak DMA1_Channel5_IRQHandler
    .set DMA1_Channel5_IRQHandler, trap_handler
    .weak USBHS_IRQHandler
    .set USBHS_IRQHandler, trap_handler

    .balign 4
reset_handler:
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
    /* 例外/未使用の割り込みは trap_handler で停止。割り込みはベクタ表 (絶対アドレス方式) で受ける */
    la t0, _start
    ori t0, t0, 3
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
    /* グローバル割り込みを許可 (各割り込みの許可は PFIC 側) */
    csrsi mstatus, 8
    li a0, 0
    li a1, 0
    call main
7:  j 7b

    .balign 4
    .globl trap_handler
trap_handler:
    j trap_handler
