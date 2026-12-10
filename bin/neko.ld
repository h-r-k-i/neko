OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386)
ENTRY(_start)

PHDRS
{
    load PT_LOAD FLAGS(7);
}

SECTIONS
{
    . = 0x200000;

    _kernel_start = .;

    .multiboot : {
        KEEP(*(.multiboot))
    } : load

    .sblc : {
        KEEP(*(.sblc))
    } : load

    .text : { 
        *(.text .text.*)
    } : load

    .rodata : {
        *(.rodata .rodata.*)
    } : load

    .data : {
        *(.data .data.*)
    } : load

    .bss : { 
        *(COMMON)
        *(.bss .bss.*)
    } : load
    /DISCARD/ : {
        *(.note.GNU-stack)
        *(.eh_frame .eh_frame.*)
        *(.comment)
    }

    _kernel_end = .;
}