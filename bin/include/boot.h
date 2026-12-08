#ifndef BOOT_H
#define BOOT_H

#include <stdint.h>
#include <stddef.h>

#define WhatTheFuck 0xFF // error for when something goes horribly wrong and I don't know what to do about it

/// Arc-C bootloader data structures

#define E820_MAX_ENTRIES 128
#define E820_ENTRY_SIZE 24
#define SBL_BOOTLOADER_MAP_COUNT 13

#define ARC_C_MEMORY 1ULL
#define ARC_C_CPU 1ULL << 4
#define ARC_C_FIRMWARE 1ULL << 7
#define ARC_C_DISPLAY 1ULL << 17

#define ARCC_MAGIC UINT64_C(0x4F4B454E4F4B454E)

#define FW_MAGIC UINT64_C(0x21736D6B2E6E6F67)

typedef struct __attribute__((packed)) {
    char magic[8];
    uint64_t checksum;
    uint64_t flags;
    uint64_t sgalf;
    uint64_t first;
} SBL_Data;

typedef struct __attribute__((packed)) {
    uint16_t data;
    uint16_t next;
} SBL_Node;

// Memory map entry types

typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint16_t entry_count;
    uint16_t first; // This exists solely to guide the first memory map entry; it'll end up being occupied by part of the first memmap entry. Do not use for ANYTHING ELSE.
} SBL_E820_Header;

typedef struct __attribute__((packed)) {
    uint64_t Address;
    uint64_t Size;
    uint32_t Type;
    uint32_t RESERVED;
} E820h_Map_Entry;

typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint16_t extended_memory_1k;
    uint16_t extended_memory_64k;
    uint16_t configured_memory_1k;
    uint16_t configured_memory_64k;
} SBL_E801_Map;

typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint16_t memory_above_1M;
} SBL_88_Map;

// Firmware

typedef struct __attribute__((packed)) {
    char magic[8];
    uint64_t entry_count;

    uint32_t RSDPPointer;
    uint32_t RSDPLength;
    uint64_t resv1;

    uint32_t SMBIOSPointer;
    uint32_t SMBIOSLength;
    uint64_t resv2;
} SBL_FirmwareMap;

// Display

typedef struct __attribute__((packed)) {
    char Signature[16];
    uint16_t size;
    uint32_t VGAPointer;
    uint32_t count;
    uint32_t VGAModePointer;
    uint16_t fhd;
    char resv[16];
} SBL_DisplayInfoBlock;

// need these
#define VBE_INFO_VERSION_2 0x0200
#define VBE_INFO_VERSION_3 0x0300

typedef struct __attribute__((packed)) {
    char Signature[4];
    uint16_t Version;
    uint16_t OemStringPtr[2];
    uint8_t Capabilities[4];
    uint16_t VideoModePtr[2];
    uint16_t TotalMemory;
    uint8_t resv[492];
} VBEInfoBlock;

typedef struct __attribute__((packed)) {
    uint16_t Attributes;
    uint8_t Window_A;
    uint8_t Window_B;
    uint16_t Granularity;
    uint16_t WindowSize;
    uint16_t Segment_A;
    uint16_t Segment_B;
    uint32_t WinFuncPtr;
    uint16_t Pitch;
    uint16_t Width;
    uint16_t Height;
    uint8_t WChar;
    uint8_t YChar;
    uint8_t Planes;
    uint8_t bpp;
    uint8_t Banks;
    uint8_t MemoryModel;
    uint8_t BankSize;
    uint8_t ImagePages;
    uint8_t resv1;
    uint8_t RedMask;
    uint8_t RedPosition;
    uint8_t GreenMask;
    uint8_t GreenPosition;
    uint8_t BlueMask;
    uint8_t BluePosition;

    uint8_t ReservedMask;
    uint8_t ReservedPosition;

    uint8_t DirectColorAttributes;
    uint32_t FramebufferAddress;
    uint32_t OffScreenMemOffset;
    uint16_t OffScreenMemSize;

    uint16_t LinearPitch;
    uint8_t BankedImagePages;
    uint8_t LinearImagePages;

    uint8_t LinearRedMask;
    uint8_t LinearRedPosition;
    uint8_t LinearGreenMask;
    uint8_t LinearGreenPosition;
    uint8_t LinearBlueMask;
    uint8_t LinearBluePosition;
    uint8_t LinearReservedMask;
    uint8_t LinearReservedPosition;

    uint32_t MaxPixelClock;
    uint8_t resv3[190];
} VBEModeInfoBlock;

/// Multiboot bootloader data structures

// todo: add

/// Limine bootloader data structures

// todo: add

/// Neko bootloader data structures

typedef enum {
    MTT_UNKNOWN = 0,
    USABLE,
    RESERVED,
    ACPI_RECLAIMABLE,
    ACPI_NVS,
    BAD
} memory_type_t;

typedef struct {
    uint64_t base;
    uint64_t length;
    memory_type_t type;
} memory_entry_t;

// _Static_assert(sizeof(memory_entry_t) == 24, "memory_entry_t must be 24 bytes");
extern memory_entry_t miaup[128];

#define BFT_CPUID_AVAILABLE 1ULL
#define BFT_LM_AVAILABLE 1ULL << 1
#define BFT_ENTROPY_AVAILABLE 1ULL << 2

typedef struct {
    uint64_t flag1;
} bootloader_features_t;

extern bootloader_features_t blf;

typedef struct {
    uint64_t address;
    uint32_t length;
} firmware_entry_t;

typedef struct {
    firmware_entry_t rsdp;
    firmware_entry_t smbios;
} firmware_map_t;


extern firmware_map_t fm;

typedef struct {
    uintptr_t address;
    
    uint32_t width;
    uint32_t height;

    uint32_t pitch;
    uint8_t bpp;

    uint8_t red_mask;
    uint8_t red_position;

    uint8_t green_mask;
    uint8_t green_position;

    uint8_t blue_mask;
    uint8_t blue_position;
} framebuffer_t;

extern framebuffer_t fb;

/// Normalized bootloader parsing structures and functions

typedef enum {
    BTT_UNKNOWN = 0,
    ARCC,
    MULT1BOOT,
    MUL2IBOOT, // yeah i'm so fucking creative
    LIMINE // yes Neko will have Limine support
} bootloader_type_t;

#ifdef __cplusplus
extern "C" {
#endif

#define BMM_SUCCESS 0
#define BMM_UNSUPPORTED 1
#define BMM_STUPIDSTATE 2
#define BMM_BADMAGIC 3
#define BMM_BADSIZE 4
uint8_t BuildMemoryMap(bootloader_type_t bootloader, void* bootloader_data);

#define VALIDATE_SUCCESS 0
#define VALIDATE_UNSUPPORTED 1
#define VALIDATE_BADHEAD 2
#define VALIDATE_STUPIDSTATE 3
uint8_t ValidateHeader(bootloader_type_t bootloader, void* bootloader_data);

#define BFM_SUCCESS 0
#define BFM_UNSUPPORTED 1
#define BFM_BADSTATE 2
#define BFM_CPUID_FAILURE 3
uint8_t BuildFeaturesMap(bootloader_type_t bootloader, void* bootloader_data);

#define BWM_SUCCESS 0
#define BWM_UNSUPPORTED 1
#define BWM_BADSTATE 2
#define BWM_NONE 3
#define BWM_BADMAGIC 4
uint8_t BuildFirmwareMap(bootloader_type_t bootloader, void* bootloader_data);

#define BDI_SUCCESS 0
#define BDI_UNSUPPORTED 1
#define BDI_BADSTATE 2
#define BDI_BADMAGIC 3
#define BDI_BADSIZE 4
#define BDI_TOOOLD 5
uint8_t BuildDisplayInfo(bootloader_type_t bootloader, void* bootloader_data);


memory_entry_t* GetMemoryMap(void);
framebuffer_t* GetFramebufferInfo(void);
// add functions here

#ifdef __cplusplus
}
#endif

// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money
// get money get money get money get money

// clipping. - outro (midcity)

#endif // BOOT_H