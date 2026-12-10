bits 32

; Multiboot v1 header: lets QEMU -kernel (or GRUB) load us with no bootloader
; of our own. Must sit in the first 8 KiB of the file, 4-byte aligned.
MB_MAGIC    equ 0x1BADB002
MB_FLAGS    equ 0x00000003          ; bit0: page-align modules, bit1: give mem info
MB_CHECKSUM equ -(MB_MAGIC + MB_FLAGS)

; SBL-related info
SBL_MAGIC   equ 0x4F4B454E ; "NEKO", SBL checksum

section .multiboot
align 4
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECKSUM

section .sblc
align 8

.MAGIC      db      "NEKONEKO"
.MAJOR      dw      26
.MINOR      dw      10
.SIZE       dd      64
.FLAGS      dq      0
.STACK      dq      0
.PADDING    times   24  db  0
.CHECKSUM   dq      0x350764EA1A2E2546 ; for now lets just do this syfm

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start, PMMBitMap
extern kernel_main, externNekoExcptCPP

%macro ISR_NOERR 1
    %assign vector %1
global isr%+vector
isr%+vector:
    push dword 0
    push dword vector
    jmp isr_common
%endmacro

%macro ISR_ERR 1
    %assign vector %1
global isr%+vector
isr%+vector:
    push dword vector
    jmp isr_common
%endmacro

_start:
    cli
    lgdt [gdtr]

    jmp 0x08:reload

reload:
    mov ecx, eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov eax, ecx
    ; Multiboot leaves ESP undefined, so set up our own stack.
    mov esp, stack_top
    ; eax = multiboot magic (0x2BADB002), ebx = multiboot info pointer
    ; or:
    ; eax = SBL_MAGIC, ebx = Arc-C info pointer
    push ebx
    push eax

    cld

    call kernel_main

hang:
    cli
    hlt
    jmp hang

isr_common:
    pushad
    cld
    push esp
    call externNekoExcptCPP
    add esp, 4
    popad
    add esp, 8
    iretd


GDT:
    dq 0x0000000000000000 ; null desc
    dq 0x00CF9B000000FFFF ; code desc
    dq 0x00CF93000000FFFF ; data desc
GDT_END:

gdtr:
    dw GDT_END - GDT - 1
    dd GDT


BullshitAhhIDT:
    %assign i 0
    %rep 0x08
        ISR_NOERR i
        %assign i i + 1
    %endrep
    ISR_ERR 0x08
    ISR_NOERR 0x09
    ISR_ERR 0x0A
    ISR_ERR 0x0B
    ISR_ERR 0x0C
    ISR_ERR 0x0D
    ISR_ERR 0x0E
    ISR_NOERR 0x0F
    ISR_NOERR 0x10
    ISR_ERR 0x11
    ISR_NOERR 0x12
    ISR_NOERR 0x13
    ISR_NOERR 0x14
    ISR_ERR 0x15
    %assign i 0x16
    %rep 0x07
        ISR_NOERR i
        %assign i i + 1
    %endrep
    ISR_ERR 0x1D
    ISR_ERR 0x1E
    ISR_NOERR 0x1F

    %assign i 0x20
    %rep 0xE0
        ISR_NOERR i
        %assign i i + 1
    %endrep

section .rodata
align 4

global isr_table

isr_table:
    %assign i 0
    %rep 256
        dd isr%+i
        %assign i i + 1
    %endrep

section .bss
align 4096
PMMBitMap:
    resb 128 * 1024