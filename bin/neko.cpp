#include <stdint.h>
#include "neko.hpp"
#include "boot.h"
#include "consoleio.h"

/*******************************************************************************************
 * 
 * FILENAME:    neko.c (should be prekernel.c but whatever fuck you)
 * NAME:        Neko prekernel
 * DESCRIPTION: C entry point for the Neko kernel. This is intended to function as a
 *              prekernel for Neko; however, I want something to post by New Year's Eve,
 *              so this is a temporary stub kernel. Later, this will be replaced with a
 *              proper prekernel.
 *              
 * AUTHOR:      Renee Graves
 * DATE:        30 November 2026
 * COPYRIGHT:   Haruki Media Group
 * LICENSE:     MIT License (./LICENSE)
 *******************************************************************************************/

static inline void debug_putc(char c) {
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(c), "Nd"((uint16_t)0xE9)
    );
}

void kernel_main(uint32_t magicNumber, uint32_t infoPointer) {
    // uint16_t * vmem = (uint16_t *)0xB8000;

    const char * msg = "test from neko kernel_main(). if this is shown, we are in neko 32-bit kernel space.";
    // for (int i = 0; msg[i] != '\0'; i++) {
    //     vmem[i] = (uint16_t)msg[i] | 0x0F00; // White on Black
    // }

    if (magicNumber == NEKO_MAGIC) {
        // find the Arc-C info structure and do something with it
        SBL_Data* sblData = (SBL_Data*)infoPointer;
        if (ValidateHeader(ARCC, sblData) != VALIDATE_SUCCESS) {
            debug_putc('F'); // if
            debug_putc('U'); // you're
            debug_putc('C'); // upset
            debug_putc('K'); // about
            debug_putc(' '); // the
            debug_putc('Y'); // homophobic
            debug_putc('O'); // slur
            debug_putc('U'); // please
            debug_putc(' '); // consult
            debug_putc('F'); // my
            debug_putc('A'); // girlfriend
            debug_putc('G'); // (we
            debug_putc('G'); // are
            debug_putc('O'); // both
            debug_putc('T'); // women)
            halt(); // invalid Arc-C header
        }
        if ((sblData->flags & ARC_C_MEMORY) == 0) {
            debug_putc('1');
            halt(); // no memory map present
        }
        if ((sblData->flags & ARC_C_CPU) == 0) {
            debug_putc('2');
            halt(); // no cpu features present
        }
        if ((sblData->flags & ARC_C_DISPLAY) == 0) {
            debug_putc('3');
            halt(); // kinda need the display info block sir
        }

        // look for the display info block in the bootloader memory map
        uint64_t nodemap = sblData->flags | sblData->sgalf;
        SBL_Node* node = (SBL_Node*)(sblData->first);

        for (uint64_t search = 1ULL; search < (1ULL << 17); search <<= 1) {
            if (nodemap & search) {
                if (!node) {
                    debug_putc('E');
                    halt();
                }
                node = (SBL_Node*)(node->next);
            }
        }
        SBL_DisplayInfoBlock* dib = (SBL_DisplayInfoBlock*)(node->data);
        for (int i = 0; i < 4; i++) {
            if (dib->Signature[4 * i] != 'v') halt();
            if (dib->Signature[4 * i + 1] != 'i') halt();
            if (dib->Signature[4 * i + 2] != 's') halt();
            if (dib->Signature[4 * i + 3] != 'b') halt();
            debug_putc('F');
        }
        debug_putc('1');
        if (dib->fhd == 0xFFFF) halt(); // no valid VBE mode found
        if (dib->count == 0) halt(); // no valid VBE mode found
        debug_putc('G');
        VBEModeInfoBlock* vbeMib = (VBEModeInfoBlock*)(dib->VGAModePointer);

        pixel_t white = {255, 255, 255};
        pixel_t red = {255, 0, 0};
        init_consoleio(vbeMib);
        if (ValidateVBE() == 0) {
            debug_putc('H');
            halt(); // invalid VBE mode
        }
        // for (uint16_t y = 0; y < vbeMib->Height; y++) {
        //     for (uint16_t x = 0; x < vbeMib->Width; x++) {
        //         coord_t coord = {x, y};
        //         console_putp(coord, white);
        //     }
        // }

        for (uint8_t i = 0; msg[i] != '\0'; i++) {
            coord_t coord = {(i * 8) % vbeMib->Width, (i * 8) / vbeMib->Width * 16};
            console_putchar(msg[i], coord, red);
        }
        // coord_t coord = {0, 0};
        // console_putchar('A', coord, white);

    }
    else {
        debug_putc('A');
        halt(); // idk what to fucking do with multiboot rn
    }

    while (1) { asm("hlt"); }
}

void halt() {
    asm("cli"); // disable interrupts
    while (1) { asm("hlt"); }
}