#ifndef SBL_H
#define SBL_H

#include <stdint.h>
#include <stddef.h>

#define E820_MAX_ENTRIES 128
#define E820_ENTRY_SIZE 24
#define SBL_BOOTLOADER_MAP_COUNT 13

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

typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint16_t entry_count;
    uint16_t first; // This exists solely to guide the first memory map entry; it'll end up being occupied by part of the first memmap entry. Do not use for ANYTHING ELSE.
} SBL_E820_Header;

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

typedef struct __attribute__((packed)) {
    uint8_t year; // something something y2k
    uint8_t week;
    uint8_t day;
} SBL_BootloaderVersion;

typedef struct __attribute__((packed)) {
    uint8_t year;
    uint8_t month;
} SBL_ContractVersion;

typedef struct __attribute__((packed)) {
    char magic[4];
    char name[4];
    SBL_BootloaderVersion version;
    SBL_ContractVersion contract;

} SBL_Identity;

typedef struct __attribute__((packed)) {
    char Signature[16];
    uint16_t size;
    uint32_t VGAPointer;
    uint32_t count;
    uint32_t VGAModePointer;
    uint16_t fhd;
    char resv[16];
} SBL_DisplayInfoBlock;

typedef struct __attribute__((packed)) {
    uint64_t Address;
    uint64_t Size;
    uint32_t Status;
} SBL_BootloaderMemoryMapEntry;

typedef struct __attribute__((packed)) {
    char Signature[16];
    uint32_t count;
    SBL_BootloaderMemoryMapEntry entries[SBL_BOOTLOADER_MAP_COUNT];
} SBL_BMM;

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
    uint16_t resv2;
    uint8_t DirectColorAttributes;
    uint32_t FramebufferAddress;
    uint32_t OffScreenMemOffset;
    uint16_t OffScreenMemSize;
    uint8_t resv3[206];
} VBEModeInfoBlock;

#endif // SBL_H