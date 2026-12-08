#include "boot.h"
#include "consoleio.h"

memory_entry_t miaup[128] = {0};
bootloader_features_t blf = {0};
firmware_map_t fm = {0};
framebuffer_t fb = {0};

uint64_t min(uint64_t a, uint64_t b) {
    return (a < b) ? a : b;
}

uint8_t ValidateHeader(bootloader_type_t bootloader, void* bootloader_data) {
    switch (bootloader) {
        case BTT_UNKNOWN: return VALIDATE_UNSUPPORTED; // unsupported bootloader
        case ARCC: {
            debug_print("[BOOT::ValidateHeader] Validating Arc-C header\n\r");
            if ((uint64_t)bootloader_data > 0x10000 - sizeof(SBL_Data)) return (VALIDATE_STUPIDSTATE); // hey fun fact dipshit the Arc-C struct is supposed to be in 16-bit zero-segment memory
            if ((uint16_t)(bootloader_data) < 0x500) return (VALIDATE_STUPIDSTATE); // why the fuck is the Arc-C structure in the IVT?
            SBL_Data* sblData = (SBL_Data*)bootloader_data;
            // validate the SBL_Data structure
            if (sblData->magic[0] != 'N' || sblData->magic[1] != 'E' || sblData->magic[2] != 'K' || sblData->magic[3] != 'O' ||
            sblData->magic[4] != 'N' || sblData->magic[5] != 'E' || sblData->magic[6] != 'K' || sblData->magic[7] != 'O')
            return (VALIDATE_BADHEAD); // invalid SBL magic
            uint64_t val = sblData->checksum + sblData->flags + sblData->sgalf + ARCC_MAGIC;
            if (val != 0xFFFFFFFFFFFFFFFF) return (VALIDATE_BADHEAD); // invalid SBL checksum

            // some other checks that validate that the header points to a usable structure
            if ((sblData->flags & ARC_C_MEMORY) == 0) return (VALIDATE_STUPIDSTATE); // no memory map present, this state should be impossible if the bootloader is working correctly
            if (sblData->first < 0x500) return (VALIDATE_STUPIDSTATE); // why the fuck is the first node in the IVT?

            // yeah idk any other checks this should be fine
            return VALIDATE_SUCCESS;
        }
        case MULT1BOOT: return (VALIDATE_UNSUPPORTED); // unsupported bootloader
        case MUL2IBOOT: return (VALIDATE_UNSUPPORTED); // unsupported bootloader
        case LIMINE: return (VALIDATE_UNSUPPORTED); // unsupported bootloader
        default: return WhatTheFuck; // unknown error
    }
}

uint8_t BuildMemoryMap(bootloader_type_t bootloader, void* bootloader_data) {
    switch (bootloader) {
        case BTT_UNKNOWN: return BMM_UNSUPPORTED; // unsupported bootloader
        case ARCC: {
            debug_print("[BOOT::BuildMemoryMap] Building memory map from Arc-C header\n\r");
            SBL_Data* sblData = (SBL_Data*)bootloader_data;
            uint8_t flag = sblData->flags & 0x01ULL;
            uint8_t glaf = sblData->sgalf & 0x01ULL;

            // no memory map present, this state should be FUCKING IMPOSSIBLE
            // but perhaps SOME IDIOT decided "eh the OS doesn't need a memory map"
            // and passed it along. If you do this I fucking despise you. It's not
            // that hard to follow a fucking implementation. It's less than two
            // thousand lines and most of that is just assembly bullshit. If you're
            // writing a bootloader and you can't do assembly give up.
            // BREAKING NEWS: Man invents fictional scenario and then gets angry about it.
            if ((flag | glaf) == 0) return (BMM_STUPIDSTATE);

            // lwky i'm just following what I wrote in SBLReader.c lmao
            // return (flag | (glaf << 1));
            switch (flag | (glaf << 1)) {
                case 0x00: return (WhatTheFuck); // yeah see this is only possible if somehow flag | glaf is 0 which should have been caught a few instructions ago. Something is very wrong if this happens. If you get this state, I recommend getting a lottery ticket.
                case 0x01: {
                    debug_print("[BOOT::BuildMemoryMap] Building E820 memory map\n\r");
                    // E820 map
                    SBL_E820_Header* header = (SBL_E820_Header*)(((SBL_Node*)(sblData->first & 0xFFFF))->data & 0xFFFF);
                    if (header->magic != 0xE820) return (BMM_BADMAGIC);
                    if (header->entry_count > E820_MAX_ENTRIES) return (BMM_BADSIZE);
                    if (header->entry_count == 0) return (BMM_STUPIDSTATE); // no entries, this is a bad state
                    E820h_Map_Entry* entries = (E820h_Map_Entry*)(&header->first);
                    for (uint16_t i = 1; i <= header->entry_count; i++) {
                        miaup[i].base = entries[i - 1].Address;
                        miaup[i].length = entries[i - 1].Size;
                        switch (entries[i - 1].Type) {
                            case 1: miaup[i].type = USABLE; break;
                            case 2: miaup[i].type = RESERVED; break;
                            case 3: miaup[i].type = ACPI_RECLAIMABLE; break;
                            case 4: miaup[i].type = ACPI_NVS; break;
                            default: miaup[i].type = BAD; break;
                        }
                    }
                    miaup[1].base += 0x1000;
                    miaup[1].length -= 0x1000;

                    miaup[0].base = 0x00000000;
                    miaup[0].length = 0x00001000;
                    miaup[0].type = RESERVED;

                    
                    goto dumbJump;
                }
                case 0x02: {
                    // 88h map
                    debug_print("[BOOT::BuildMemoryMap] Building 88h memory map (why do you make me suffer this way?)\n\r");
                    SBL_88_Map* map = (SBL_88_Map*)(sblData);

                    if (map->magic != 0x0088) return (BMM_BADMAGIC);

                    // low memory
                    uint16_t conv_kb = *(volatile uint16_t*)0x413;
                    uint32_t ebda_base = (uint32_t)conv_kb * 1024;

                    miaup[0].base   = 0x00000000;
                    miaup[0].length = 0x00001000; // 4 KiB, reserved for the IDT, GDT, maybe paging? who knows.
                    miaup[0].type   = RESERVED;

                    miaup[1].base   = 0x00001000;
                    miaup[1].length = ebda_base;
                    miaup[1].type   = USABLE;

                    miaup[2].base   = ebda_base;
                    miaup[2].length = 0x100000 - miaup[2].base; // fuck it
                    miaup[2].type   = RESERVED;

                    miaup[3].base   = 0x00100000;
                    miaup[3].length = map->memory_above_1M * 1024u;
                    miaup[3].type   = USABLE;
                    goto dumbJump;
                }
                case 0x03: {
                    // E801 map
                    debug_print("[BOOT::BuildMemoryMap] Building E801 memory map\n\r");
                    SBL_E801_Map* map = (SBL_E801_Map*)(sblData->first);
                    if (map->magic != 0xE801) return (BMM_BADMAGIC);

                    if (map->extended_memory_1k == 0 && map->extended_memory_64k == 0) {
                        map->extended_memory_1k  = map->configured_memory_1k;
                        map->extended_memory_64k = map->configured_memory_64k;
                    } else if (map->configured_memory_1k == 0 && map->configured_memory_64k == 0) {
                        map->configured_memory_1k  = map->extended_memory_1k;
                        map->configured_memory_64k = map->extended_memory_64k;
                    }

                    uint32_t kb_1_16  = min(map->extended_memory_1k,  map->configured_memory_1k);
                    uint32_t blk_16up = min(map->extended_memory_64k, map->configured_memory_64k);

                    if (kb_1_16 == 0 && blk_16up == 0) return (BMM_STUPIDSTATE);
                    if (kb_1_16 > 0x3C00) return (BMM_BADSIZE);

                    // low memory
                    uint16_t conv_kb = *(volatile uint16_t*)0x413;
                    uint32_t ebda_base = (uint32_t)conv_kb * 1024;

                    miaup[0].base   = 0x00000000;
                    miaup[0].length = 0x00001000; // 4 KiB, reserved for the IDT, GDT, maybe paging? who knows.
                    miaup[0].type   = RESERVED;

                    miaup[1].base   = 0x00001000;
                    miaup[1].length = ebda_base;
                    miaup[1].type   = USABLE;

                    miaup[2].base   = ebda_base;
                    miaup[2].length = 0x100000 - miaup[2].base; // fuck it
                    miaup[2].type   = RESERVED;

                    int n = 3;
                    if (kb_1_16) {
                        miaup[n].base   = 0x00100000;
                        miaup[n].length = kb_1_16 * 1024u;
                        miaup[n].type   = USABLE;
                        n++;
                    }
                    if (blk_16up) {
                        miaup[n].base   = 0x01000000;                       // 16 MiB i think. I mean I know it's supposed to be 16 MiB but idk if I wrote that. Well technically I do know. I didn't. Claude did.
                        miaup[n].length = (uint32_t)blk_16up * 64 * 1024u;
                        miaup[n].type   = USABLE;
                        n++;
                    }
                    goto dumbJump;
                }
                default: return (WhatTheFuck); // unknown error
            }
            dumbJump:
                debug_print("[BOOT::BuildMemoryMap] Ranges:\n\r");
                for (uint8_t i = 0; i < E820_MAX_ENTRIES; i++) {
                    if (miaup[i].type == MTT_UNKNOWN) break;
                    debug_print("[BOOT::BuildMemoryMap]    Range ");
                    debug_itox(miaup[i].base, 64);
                    debug_print(" - ");
                    debug_itox(miaup[i].base + miaup[i].length, 64);
                    debug_print(" is ");
                    switch (miaup[i].type) {
                        case USABLE: debug_print("usable\n\r"); break;
                        case RESERVED: debug_print("reserved\n\r"); break;
                        case ACPI_RECLAIMABLE: debug_print("ACPI reclaimable memory\n\r"); break;
                        case ACPI_NVS: debug_print("ACPI preserved memory\n\r"); break;
                        case BAD: debug_print("bad memory\n\r"); break;
                        default: debug_print("unknown\n\r"); break;
                    }
                }
                return BMM_SUCCESS;
        }
        case MULT1BOOT: return (BMM_UNSUPPORTED); // unsupported bootloader
        case MUL2IBOOT: return (BMM_UNSUPPORTED); // unsupported bootloader
        case LIMINE: return (BMM_UNSUPPORTED); // unsupported bootloader
        default: return (WhatTheFuck); // unknown error
    }
}

uint8_t BuildFeaturesMap(bootloader_type_t bootloader, void* bootloader_data) {
    switch (bootloader) {
        case BTT_UNKNOWN: return BFM_UNSUPPORTED; // unsupported bootloader
        case ARCC: {
            debug_print("[BOOT::BuildFeaturesMap] Building features map from Arc-C header\n\r");
            SBL_Data* sblData = (SBL_Data*)bootloader_data;
            uint64_t flag = sblData->flags & ARC_C_CPU;
            uint64_t glaf = sblData->sgalf & ARC_C_CPU;
            if ((glaf & flag) != 0) return BFM_BADSTATE; // no CPU features present
            if ((flag | glaf) == 0) return BFM_BADSTATE; // no CPU features present
            if (glaf != 0) return BFM_CPUID_FAILURE; // CPUID not available

            SBL_Node* node = (SBL_Node*)(sblData->first);
            uint64_t tt = sblData->flags | sblData->sgalf;

            for (uint64_t bit = 1; bit < ARC_C_FIRMWARE; bit <<= 1) {
                if (tt & bit) node = (SBL_Node*)(node->next);
            }
            uint64_t* flags_ptr = (uint64_t*)(node->data);
            blf.flag1 = *flags_ptr;

            if (blf.flag1 & BFT_CPUID_AVAILABLE) {
                debug_print("[BOOT::BuildFeaturesMap] CPUID available\n\r");
            } else {
                debug_print("[BOOT::BuildFeaturesMap] CPUID not available\n\r");
                return BFM_CPUID_FAILURE; // no CPUID support, this is a bad state
            }
            if (blf.flag1 & BFT_LM_AVAILABLE) {
                debug_print("[BOOT::BuildFeaturesMap] Long mode available\n\r");
            } else {
                debug_print("[BOOT::BuildFeaturesMap] Long mode not available\n\r");
            }
            if (blf.flag1 & BFT_ENTROPY_AVAILABLE) {
                debug_print("[BOOT::BuildFeaturesMap] Entropy available\n\r");
            } else {
                debug_print("[BOOT::BuildFeaturesMap] Entropy not available\n\r");
            }
            return BFM_SUCCESS;
        }
        case MULT1BOOT: return BFM_UNSUPPORTED; // unsupported bootloader
        case MUL2IBOOT: return BFM_UNSUPPORTED; // unsupported bootloader
        case LIMINE: return BFM_UNSUPPORTED; // unsupported bootloader
        default: return WhatTheFuck; // unknown error
    }
}

uint8_t BuildFirmwareMap(bootloader_type_t bootloader, void* bootloader_data) {
    switch (bootloader) {
        case BTT_UNKNOWN: return BFM_UNSUPPORTED; // unsupported bootloader
        case ARCC: {
            debug_print("[BOOT::BuildFirmwareMap] Building firmware map from Arc-C header\n\r");
            SBL_Data* sblData = (SBL_Data*)bootloader_data;
            uint64_t flag = sblData->flags & ARC_C_FIRMWARE;
            uint64_t glaf = sblData->sgalf & ARC_C_FIRMWARE;
            if ((glaf | flag) == 0) return BWM_NONE;
            if (glaf != 0) return BWM_BADSTATE; // firmware not available

            SBL_Node* node = (SBL_Node*)(sblData->first);
            uint64_t tt = sblData->flags | sblData->sgalf;

            for (uint64_t bit = 1; bit < ARC_C_FIRMWARE; bit <<= 1) {
                if (tt & bit) node = (SBL_Node*)(node->next);
            }

            // for (int i = 1; (ARC_C_FIRMWARE >> i) == 1; i++) {
            //     uint64_t tt = sblData->flags | sblData->sgalf;
            //     if (tt & (1ULL << i)) node = (SBL_Node*)(node->next);
            // }

            SBL_FirmwareMap* map = (SBL_FirmwareMap*)(node->data);
            // 2026 contender for worst code written?
            if (map->magic[0] != 'g') return BWM_BADMAGIC;
            if (map->magic[1] != 'o') return BWM_BADMAGIC;
            if (map->magic[2] != 'n') return BWM_BADMAGIC;
            if (map->magic[3] != '.') return BWM_BADMAGIC;
            if (map->magic[4] != 'k') return BWM_BADMAGIC;
            if (map->magic[5] != 'm') return BWM_BADMAGIC;
            if (map->magic[6] != 's') return BWM_BADMAGIC;
            if (map->magic[7] != '!') return BWM_BADMAGIC;

            if (map->RSDPLength == 0 || map->RSDPPointer < 0xFFFF) return BWM_BADSTATE; // invalid RSDP pointer or length
            if (map->SMBIOSLength == 0 || map->SMBIOSPointer < 0xFFFF) return BWM_BADSTATE; // invalid SMBIOS pointer or length
            fm.rsdp.address = map->RSDPPointer;
            fm.rsdp.length = map->RSDPLength;
            fm.smbios.address = map->SMBIOSPointer;
            fm.smbios.length = map->SMBIOSLength;

            debug_print("[BOOT::BuildFirmwareMap] RSDP found at ");
            debug_itox(fm.rsdp.address, 32);
            debug_print("\n\r");
            debug_print("[BOOT::BuildFirmwareMap] SMBIOS found at ");
            debug_itox(fm.smbios.address, 32);
            debug_print("\n\r");

            return BWM_SUCCESS;
        }
        case MULT1BOOT: return BFM_UNSUPPORTED; // unsupported bootloader
        case MUL2IBOOT: return BFM_UNSUPPORTED; // unsupported bootloader
        case LIMINE: return BFM_UNSUPPORTED; // unsupported bootloader
        default: return WhatTheFuck; // unknown error
    }
}

uint8_t BuildDisplayInfo(bootloader_type_t bootloader, void* bootloader_data) {
    switch (bootloader) {
        case BTT_UNKNOWN: return BDI_UNSUPPORTED; // unsupported bootloader
        case ARCC: {
            debug_print("[BOOT::BuildDisplayInfo] Building display info from Arc-C header\n\r");
            SBL_Data* sblData = (SBL_Data*)bootloader_data;
            uint64_t flag = sblData->flags & ARC_C_DISPLAY;
            uint64_t glaf = sblData->sgalf & ARC_C_DISPLAY;
            if ((glaf | flag) == 0) return BDI_UNSUPPORTED; // no display info present
            if (glaf != 0) return BDI_BADSTATE; // display info not available
            
            SBL_Node* node = (SBL_Node*)(sblData->first);
            uint64_t tt = sblData->flags | sblData->sgalf;

            for (uint64_t bit = 1; bit < ARC_C_DISPLAY; bit <<= 1) {
                if (tt & bit) node = (SBL_Node*)(node->next);
            }

            SBL_DisplayInfoBlock* dib = (SBL_DisplayInfoBlock*)(node->data);

            for (int i = 0; i < 16; i += 4) {
                if (dib->Signature[i] != 'v') {
                    debug_print("[BOOT::BuildDisplayInfo] Invalid display info signature\n\r");
                    return BDI_BADMAGIC;
                }
                if (dib->Signature[i + 1] != 'i') {
                    debug_print("[BOOT::BuildDisplayInfo] Invalid display info signature\n\r");
                    return BDI_BADMAGIC;
                }
                if (dib->Signature[i + 2] != 's') {
                    debug_print("[BOOT::BuildDisplayInfo] Invalid display info signature\n\r");
                    return BDI_BADMAGIC;
                }
                if (dib->Signature[i + 3] != 'b') {
                    debug_print("[BOOT::BuildDisplayInfo] Invalid display info signature\n\r");
                    return BDI_BADMAGIC;
                }
            }

            if (dib->size != sizeof(SBL_DisplayInfoBlock)) {
                debug_print("[BOOT::BuildDisplayInfo] Invalid display info size\n\r");
                return BDI_BADSIZE;
            }

            if (((VBEInfoBlock*)dib->VGAPointer)->Version < VBE_INFO_VERSION_3) {
                debug_print("[BOOT::BuildDisplayInfo] VBE version is less than 3.0, unsupported\n\r");
                return BDI_TOOOLD;
            }

            VBEModeInfoBlock* vbeModeInfo = (VBEModeInfoBlock*)dib->VGAModePointer;
            fb.address = vbeModeInfo->FramebufferAddress;
            fb.width = vbeModeInfo->Width;
            fb.height = vbeModeInfo->Height;
            fb.pitch = vbeModeInfo->LinearPitch;
            fb.bpp = vbeModeInfo->bpp;
            fb.red_mask = vbeModeInfo->LinearRedMask;
            fb.red_position = vbeModeInfo->LinearRedPosition;
            fb.green_mask = vbeModeInfo->LinearGreenMask;
            fb.green_position = vbeModeInfo->LinearGreenPosition;
            fb.blue_mask = vbeModeInfo->LinearBlueMask;
            fb.blue_position = vbeModeInfo->LinearBluePosition;

            return BDI_SUCCESS;
        }
        case MULT1BOOT: return BDI_UNSUPPORTED; // unsupported bootloader
        case MUL2IBOOT: return BDI_UNSUPPORTED; // unsupported bootloader
        case LIMINE: return BDI_UNSUPPORTED; // unsupported bootloader
        default: return WhatTheFuck; // unknown error
    }
}

memory_entry_t* GetMemoryMap(void) {
    return miaup;
}

framebuffer_t* GetFramebufferInfo(void) {
    return &fb;
}