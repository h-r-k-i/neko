#include "boot.h"

memory_entry_t miaup[128] = {0};

uint8_t ValidateHeader(bootloader_type_t bootloader, void* bootloader_data) {
    switch (bootloader) {
        case UNKNOWN: return VALIDATE_UNSUPPORTED; // unsupported bootloader
        case ARCC: {
            if ((uint64_t)bootloader_data > 0x10000 - sizeof(SBL_Data)) return VALIDATE_STUPIDSTATE; // hey fun fact dipshit the Arc-C struct is supposed to be in 16-bit zero-segment memory
            if ((uint16_t)(bootloader_data) < 0x500) return VALIDATE_STUPIDSTATE; // why the fuck is the Arc-C structure in the IVT?
            SBL_Data* sblData = (SBL_Data*)bootloader_data;
            // validate the SBL_Data structure
            if (sblData->magic[0] != 'N' || sblData->magic[1] != 'E' || sblData->magic[2] != 'K' || sblData->magic[3] != 'O' ||
            sblData->magic[4] != 'N' || sblData->magic[5] != 'E' || sblData->magic[6] != 'K' || sblData->magic[7] != 'O')
            return VALIDATE_BADHEAD; // invalid SBL magic
            uint64_t val = sblData->checksum + sblData->flags + sblData->sgalf + ARCC_MAGIC;
            if (val != 0xFFFFFFFFFFFFFFFF) return VALIDATE_BADHEAD; // invalid SBL checksum

            // some other checks that validate that the header points to a usable structure
            if ((sblData->flags & ARC_C_MEMORY) == 0) return VALIDATE_STUPIDSTATE; // no memory map present, this state should be impossible if the bootloader is working correctly
            if (sblData->first < 0x500) return VALIDATE_STUPIDSTATE; // why the fuck is the first node in the IVT?

            // yeah idk any other checks this should be fine
            return VALIDATE_SUCCESS;
        }
        case MULT1BOOT: return VALIDATE_UNSUPPORTED; // unsupported bootloader
        case MUL2IBOOT: return VALIDATE_UNSUPPORTED; // unsupported bootloader
        case LIMINE: return VALIDATE_UNSUPPORTED; // unsupported bootloader
        default: return WhatTheFuck; // unknown error
    }
}

uint8_t BuildMemoryMap(bootloader_type_t bootloader, void* bootloader_data) {
    switch (bootloader) {
        case UNKNOWN: return BMM_UNSUPPORTED; // unsupported bootloader
        case ARCC: {
            SBL_Data* sblData = (SBL_Data*)bootloader_data;
            // validate the SBL_Data structure
            if (sblData->magic[0] != 'N' || sblData->magic[1] != 'E' || sblData->magic[2] != 'K' || sblData->magic[3] != 'O' ||
            sblData->magic[4] != 'N' || sblData->magic[5] != 'E' || sblData->magic[6] != 'K' || sblData->magic[7] != 'O')
            return BMM_BADHEAD; // invalid SBL magic
        }
        case MULT1BOOT: return BMM_UNSUPPORTED; // unsupported bootloader
        case MUL2IBOOT: return BMM_UNSUPPORTED; // unsupported bootloader
        case LIMINE: return BMM_UNSUPPORTED; // unsupported bootloader
        default: return WhatTheFuck; // unknown error
    }
}