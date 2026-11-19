#include <stdint.h>
#include "neko.h"
#include "sbl.h"
#include "consoleio.h"



void kernel_main(uint32_t magicNumber, uint32_t infoPointer) {
    // uint16_t * vmem = (uint16_t *)0xB8000;

    // const char * msg = "test from neko kernel_main(). if this is shown, we are in neko 32-bit kernel space          ";
    // for (int i = 0; msg[i] != '\0'; i++) {
    //     vmem[i] = (uint16_t)msg[i] | 0x0F00; // White on Black
    // }

    if (magicNumber == NEKO_MAGIC) {
        // find the Arc-C info structure and do something with it
        SBL_Data* sblData = (SBL_Data*)infoPointer;
        if (sblData->magic[0] != 'N' || sblData->magic[1] != 'E' || sblData->magic[2] != 'K' || sblData->magic[3] != 'O' ||
            sblData->magic[4] != 'N' || sblData->magic[5] != 'E' || sblData->magic[6] != 'K' || sblData->magic[7] != 'O')
            halt(); // invalid SBL magic
        
        uint64_t val = 0;
        for (int i = 0; i < sizeof(SBL_Data) / sizeof(uint64_t); i++) {
            val += ((uint64_t*)sblData)[i];
        }
        if (val != 0xFFFFFFFFFFFFFFFF) halt(); // invalid SBL checksum
        if ((sblData->flags & (1ULL << 17)) == 0) halt(); // kinda need the display info block sir

        // look for the display info block in the bootloader memory map
        uint64_t nodemap = sblData->flags | sblData->sgalf;
        SBL_Node* node = (SBL_Node*)(sblData->first);

        for (uint64_t search = 1ULL; search < (1ULL << 17); search <<= 1) {
            if (nodemap & search) {
                if (!node) halt();
                node = (SBL_Node*)(node->next);
            }
        }
        SBL_DisplayInfoBlock* dib = (SBL_DisplayInfoBlock*)(node->data);
        for (int i = 0; i < 16; i++) {
            if (dib->Signature[4 * i] != 'v') halt();
            if (dib->Signature[4 * i + 1] != 'i') halt();
            if (dib->Signature[4 * i + 2] != 's') halt();
            if (dib->Signature[4 * i + 3] != 'b') halt();
        }
        if (dib->fhd == 0xFFFF) halt(); // no valid VBE mode found
        if (dib->count == 0) halt(); // no valid VBE mode found
        VBEModeInfoBlock* vbeMib = (VBEModeInfoBlock*)(dib->VGAModePointer);

        pixel_t white = {255, 255, 255};
        init_consoleio(vbeMib);
        for (uint16_t y = 0; y < vbeMib->Height; y++) {
            for (uint16_t x = 0; x < vbeMib->Width; x++) {
                coord_t coord = {x, y};
                console_putp(coord, white);
            }
        }

    }
    else {
        halt(); // idk what to fucking do with multiboot rn
    }

    while (1) { asm("hlt"); }
}

void halt() {
    asm("cli"); // disable interrupts
    while (1) { asm("hlt"); }
}