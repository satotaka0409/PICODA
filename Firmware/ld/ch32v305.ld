/* CH32V305CCT6: Flash 256KB @0x08000000 / SRAM 64KB @0x20000000 (工場出荷時の配分)
   オプションバイトで配分を変えた場合は FLASH_SIZE / RAM_SIZE を -Wl,--defsym で上書きする */
FLASH_SIZE = DEFINED(FLASH_SIZE) ? FLASH_SIZE : 256K;
RAM_SIZE   = DEFINED(RAM_SIZE)   ? RAM_SIZE   : 64K;

ENTRY(_start)

MEMORY
{
    /* リセット時は 0x00000000 (Flash のエイリアス) から実行されるため WCH 純正と同じくここに配置 */
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = FLASH_SIZE
    RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = RAM_SIZE
}

STACK_SIZE = 2K;

SECTIONS
{
    .text :
    {
        KEEP(*(.init))
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(.init_array))
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        __init_array_end = .;
        . = ALIGN(4);
    } > FLASH

    .eh_frame : { KEEP(*(.eh_frame*)) } > FLASH

    _sidata = LOADADDR(.data);

    .data : ALIGN(4)
    {
        _sdata = .;
        __global_pointer$ = . + 0x800;
        *(.sdata .sdata.* .data .data.*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    .bss (NOLOAD) : ALIGN(4)
    {
        _sbss = .;
        *(.sbss .sbss.* .bss .bss.* COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    .heap (NOLOAD) : ALIGN(8)
    {
        _end = .;
        PROVIDE(end = .);
    } > RAM

    .stack ORIGIN(RAM) + LENGTH(RAM) - STACK_SIZE (NOLOAD) :
    {
        _stack_bottom = .;
        _estack = . + STACK_SIZE;
    } > RAM

    /DISCARD/ : { *(.note .note.* .comment) }
}
