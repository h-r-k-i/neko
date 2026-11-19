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
global _start
extern kernel_main

_start:
    ; Multiboot leaves ESP undefined, so set up our own stack.
    mov esp, stack_top
    ; eax = multiboot magic (0x2BADB002), ebx = multiboot info pointer
    ; or:
    ; eax = SBL_MAGIC, ebx = Arc-C info pointer
    push ebx
    push eax

    call kernel_main

hang:
    cli
    hlt
    jmp hang
