#ifndef PMM_HPP
#define PMM_HPP

#include <stdint.h>
#include "boot.h"

#define PMM_FREE      0
#define PMM_RESERVED  1

// 128 KiB bitmap for physical memory management, defined in nekotest.s
extern "C" uint8_t PMMBitMap[0x20000];
extern uint32_t FrameCount, FreeFrameCount, ReservedFrameCount;

void pmm_setFrameCount(memory_entry_t* memmap);
void debug_printPMMMap();

void pmm_init(uint64_t kernel_start, uint64_t kernel_end, memory_entry_t* memmap);
void* pmm_alloc(void);
void pmm_free(void* frame);
void pmm_reserve(uint64_t base, uint64_t length);
void pmm_release(uint64_t base, uint64_t length);

uint8_t pmm_get_frame_status(uint32_t frame);
void pmm_set_frame_status(uint32_t frame, uint8_t status);

// void pmm_mark_region(uint64_t base, uint64_t length, uint8_t status);

#endif // PMM_HPP