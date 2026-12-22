OUTPUT_FORMAT(elf64-x86-64)
ENTRY(pc_entry)
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS {
    . = 0x200000;
    .text : { KEEP(*(.startup)) *(.text .text.*) } :code
    .rodata : ALIGN(64) { *(.rodata .rodata.*) } :code
    .data : ALIGN(4096) { *(.data .data.*) } :data
    .bss (NOLOAD) : ALIGN(4096) {
        __bss_lo = .; *(.bss .bss.* COMMON) . = ALIGN(4096); __bss_hi = .;
    } :data
    __heap_start = __bss_hi;
    __heap_end = 0x0f000000;
    ASSERT(__heap_start <= __heap_end, "Payload too large for PC RAM budget")
    ASSERT(pc_entry == 0x200000, "Loader entry moved")
    /DISCARD/ : { *(.eh_frame*) *(.note*) *(.comment) *(.gnu*) }
}
