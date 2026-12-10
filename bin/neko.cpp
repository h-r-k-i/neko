#include <stdint.h>
#include "neko.hpp"
#include "boot.h"
#include "consoleio.h"
#include "idt.hpp"
#include "pic.hpp"
#include "pmm.hpp"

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

bool IDTInitialized = false;
__attribute__((noreturn))
static inline void KernelPanic(KernelPanicState state) {
    if (!IDTInitialized) IDTInit();
    __asm__ volatile(
        "int $0x30"
        :
        : "a"(state)
        : "memory"
    );
    __builtin_unreachable();
}


void kernel_main(uint32_t magicNumber, uint32_t infoPointer) {
    // uint16_t * vmem = (uint16_t *)0xB8000;
    const char * msg = "test from neko kernel_main(). if this is shown, we are in neko 32-bit kernel space.";
    // for (int i = 0; msg[i] != '\0'; i++) {
    //     vmem[i] = (uint16_t)msg[i] | 0x0F00; // White on Black
    // }

    if (magicNumber == NEKO_MAGIC) {
        // find the Arc-C info structure and do something with it
        int status = 0;
        SBL_Data* sblData = (SBL_Data*)infoPointer;
        if (COM1_INIT() == 1) {
            KernelPanic(KernelPanicState::COM1_INIT_FAIL);
            halt();
        }
        debug_print("[BOOT] COM1 serial port initialized\n\r");
        if (status = ValidateHeader(ARCC, sblData), status != VALIDATE_SUCCESS) {
            switch (status) {
                case VALIDATE_UNSUPPORTED: KernelPanic(KernelPanicState::VH_UNSUPPORTED);
                case VALIDATE_BADHEAD: KernelPanic(KernelPanicState::VH_BADHEAD);
                case VALIDATE_STUPIDSTATE: KernelPanic(KernelPanicState::VH_STUPIDSTATE);
                case WhatTheFuck:
                    debug_print("Survey says: blow yo shi smoove off rn\n\r");
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
                default:
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
            }
            halt(); // invalid Arc-C header
        }
        debug_print("[BOOT] Processing memory map\n\r");
        if ((sblData->flags & ARC_C_MEMORY) == 0) {
            KernelPanic(KernelPanicState::ARCC_PRELIM_MAPFAIL);
            halt(); // no memory map present
        }
        if (status = BuildMemoryMap(ARCC, sblData), status != BMM_SUCCESS) {
            switch (status) {
                case BMM_UNSUPPORTED: KernelPanic(KernelPanicState::BM_UNSUPPORTED);
                case BMM_STUPIDSTATE: KernelPanic(KernelPanicState::BM_STUPIDSTATE);
                case BMM_BADMAGIC: KernelPanic(KernelPanicState::BM_BADMAGIC);
                case BMM_BADSIZE: KernelPanic(KernelPanicState::BM_BADSIZE);
                case WhatTheFuck:
                    debug_print("Survey says: blow yo shi smoove off rn\n\r");
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
                default:
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
            }
            halt(); // memory map build failed
        }
        if ((sblData->flags & ARC_C_CPU) == 0) {
            KernelPanic(KernelPanicState::ARCC_PRELIM_CPUFAIL);
            halt(); // no cpu features present
        }
        debug_print("[BOOT] Processing CPU features\n\r");
        if (status = BuildFeaturesMap(ARCC, sblData), status != BFM_SUCCESS) {
            switch (status) {
                case BFM_UNSUPPORTED: KernelPanic(KernelPanicState::FM_UNSUPPORTED);
                case BFM_BADSTATE: KernelPanic(KernelPanicState::FM_BADSTATE);
                case BFM_CPUID_FAILURE: KernelPanic(KernelPanicState::FM_CPUID_FAILURE);
                case WhatTheFuck:
                    debug_print("Survey says: blow yo shi smoove off rn\n\r");
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
                default:
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);

            }
            halt(); // memory map build failed
        }
        if (blf.flag1 & BFT_LM_AVAILABLE == 0) {
            KernelPanic(KernelPanicState::NO_LONG_MODE);
            halt(); // no long mode support
        }

        debug_print("[BOOT] Processing firmware map\n\r");
        if (status = BuildFirmwareMap(ARCC, sblData), status != BWM_SUCCESS) {
            switch (status) {
                case BWM_UNSUPPORTED: KernelPanic(KernelPanicState::FW_UNSUPPORTED);
                case BWM_BADSTATE: KernelPanic(KernelPanicState::FW_BADSTATE);
                case BWM_NONE: KernelPanic(KernelPanicState::FW_NONE);
                case BWM_BADMAGIC: KernelPanic(KernelPanicState::FW_BADMAGIC);
                case WhatTheFuck:
                    debug_print("Survey says: blow yo shi smoove off rn\n\r");
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
                default:
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
            }
        }
        debug_print("[BOOT] Processing display info block\n\r");
        if ((sblData->flags & ARC_C_DISPLAY) == 0) {
            KernelPanic(KernelPanicState::ARCC_PRELIM_DISPLAYFAIL);
            halt(); // kinda need the display info block sir
        }

        if (status = BuildDisplayInfo(ARCC, sblData), status != BDI_SUCCESS) {
            switch (status) {
                case BDI_UNSUPPORTED: KernelPanic(KernelPanicState::FB_UNSUPPORTED);
                case BDI_BADSTATE: KernelPanic(KernelPanicState::FB_BADSTATE);
                case BDI_BADMAGIC: KernelPanic(KernelPanicState::FB_BADMAGIC);
                case BDI_BADSIZE: KernelPanic(KernelPanicState::FB_BADSIZE);
                case BDI_TOOOLD: KernelPanic(KernelPanicState::FB_AGECONCERN);
                case WhatTheFuck:
                    debug_print("Survey says: blow yo shi smoove off rn\n\r");
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
                default:
                    KernelPanic(KernelPanicState::PANIC_IMPOSSIBLE);
            }
        }

        pixel_t white = {255, 255, 255};
        pixel_t red = {255, 0, 0};
        framebuffer_t* fb = GetFramebufferInfo();
        init_consoleio(fb);
        if (ValidateVBE() == 0) {
            debug_print("VBE mode invalid\n\r");
            halt(); // invalid VBE mode
        }
        IDTInit();
        IDTInitialized = true;

        // Remap PIC
        PIC_remap(0x20, 0x28);

        // Mask PIC interrupts
        PIC_disable();

        // NOTE: DO NOT UNCOMMENT 
        // asm("sti"); // enable interrupts

        

        // debug_print("IDT initialized, testing with a breakpoint\n\r");
        // __asm__ volatile("int $3");
        // debug_print("IDT initialized, testing with a divide error\n\r");
        // __asm__ volatile(
        //     "xor %%edx, %%edx\n\t"
        //     "mov $1, %%eax\n\t"
        //     "xor %%ecx, %%ecx\n\t"
        //     "div %%ecx\n\t"
        //     :
        //     :
        //     : "eax", "ecx", "edx", "cc"
        // );

        debug_print("Kernel loaded at ");
        debug_itox((uint64_t)_kernel_start, 64);
        debug_print(" - ");
        debug_itox((uint64_t)_kernel_end, 64);
        debug_print(" and is ");
        debug_itoa((uint64_t)(_kernel_end - _kernel_start));
        debug_print(" bytes long in 32-bit protected mode\n\r");


        for (uint8_t i = 0; msg[i] != '\0'; i++) {
            coord_t coord = {(i * 8) % fb->width, (i * 8) / fb->width * 16};
            console_putchar(msg[i], coord, white);
        }

        const char* testStr2 = "I hate homosexuals (i shouldn't say shit like this people might think im actually homophobic) (buring the LGBT flag because I hate faggots meme)";

        for (uint16_t i = 0; testStr2[i] != '\0'; i++) {
            coord_t coord = {(i * 8) % fb->width, (i * 8) / fb->width * 16};
            console_putchar(testStr2[i], coord, white); // testing writing multiple strings to the same area
        }

        debug_print("Initializing physical memory manager...\n\r");
        // PMM initialization
        pmm_init((uint64_t)_kernel_start, (uint64_t)_kernel_end, GetMemoryMap());
        pmm_reserve((uint64_t)fb->address, (uint64_t)fb->pitch * (uint64_t)fb->height);

        debug_printPMMMap();

        // the funny
        char t = '0';
        while (1) {
            coord_t coord = {0, 0};
            console_putchar(t++, coord, red);
            if (t > '9' && t < 'A') t = 'A';
            if (t > 'Z' && t < 'a') t = 'a';
            if (t > 'z') t = '0';
        }

    }
    else {
        debug_print("Magic number unrecognized or invalid\n\r");
        halt(); // idk what to fucking do with multiboot rn
    }

    while (1) { asm("hlt"); }
}

void halt() {
    debug_print("Kernel halted\n\r");
    asm("cli"); // disable interrupts
    while (1) { asm("hlt"); }
}

void externNekoExcptCPP(uint32_t frame) {
    Exception((ExceptionFrame*)frame);
}