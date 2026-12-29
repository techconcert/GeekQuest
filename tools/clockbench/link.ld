ENTRY(_start)
SECTIONS { .v 0x50000000 : { *(.vec) } .t 0x60000000 : { *(.literal .literal.* .text .text.*) } . = ALIGN(16); .d : { *(.rodata .rodata.* .data .data.*) } . = ALIGN(16); .b : { *(.bss .bss.* COMMON) } }
