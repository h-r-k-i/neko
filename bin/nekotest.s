bits 32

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

section .text
global _start
extern kernel_main

_start:
    mov edi, 0xB8000
    ; mov word [rdi],     0x0F4F  ; 'O' (0x4F), White on Black (0x0F)
    ; mov word [rdi + 2], 0x0F4B  ; 'K' (0x4B), White on Black (0x0F)
    ; mov word [rdi + 4], 0x0F21  ; '!' (0x21), White on Black (0x0F)

    call kernel_main

hang:
    hlt
    jmp hang