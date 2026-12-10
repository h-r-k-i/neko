#include "pmm.hpp"
#include "consoleio.h"

#define PMM_FRAME_SIZE 0x1000
#define PMM_FRAME_COUNT 0x100000 // 1M frames * 4 KiB = 4 GiB of physical memory
#define PMM_BITMAP_SIZE (PMM_FRAME_COUNT / 8) // 128 KiB bitmap (1 bit per frame)

// PMMBitMap is defined (reserved in .bss, 4 KiB aligned) in nekotest.s

uint32_t FrameCount, FreeFrameCount, ReservedFrameCount;

void debug_printPMMMap() {
    debug_print("[PMM] PMM statistics:\n\r");
    debug_print("[PMM] Addressable frames:  ");
    debug_itoa(FrameCount);
    debug_print("\n\r[PMM] Free frames:         ");
    debug_itoa(FreeFrameCount);
    debug_print("\n\r[PMM] Reserved frames:     ");
    debug_itoa(ReservedFrameCount);
    debug_print("\n\r[PMM] Free memory:         ");
    uint64_t freeKiB = (uint64_t)FreeFrameCount * (PMM_FRAME_SIZE / 1024);
    if (freeKiB >= 1024 * 1024) {
        debug_itoa(freeKiB / (1024 * 1024));
        debug_print(" GiB");
    }
    else if (freeKiB >= 1024) {
        debug_itoa(freeKiB / 1024);
        debug_print(" MiB");
    }
    else {
        debug_itoa(freeKiB);
        debug_print(" KiB");
    }
    debug_print("\n\r");
}

void pmm_init(uint64_t kernel_start, uint64_t kernel_end, memory_entry_t* memmap) {
    pmm_setFrameCount(memmap);
    for (uint32_t i = 0; i < PMM_BITMAP_SIZE; i++) PMMBitMap[i] = 0xFF; // mark all frames as reserved
    FreeFrameCount = 0;
    ReservedFrameCount = FrameCount;
    for (uint32_t pass = 0; pass < 2; pass++) {
        for (uint32_t i = 0; i < 128; i++) {
            if (memmap[i].length == 0) continue;

            bool usable = memmap[i].type == USABLE;
            if (pass == 0 && !usable) continue;
            if (pass == 1 && usable) continue;

            usable ? pmm_release(memmap[i].base, memmap[i].length) : pmm_reserve(memmap[i].base, memmap[i].length);
        }
    }
    // Reserve the kernel's memory region
    pmm_reserve(kernel_start, kernel_end - kernel_start);
    // and ykw reserve lower memory too
    pmm_reserve(0, 0x100000); // reserve lower 1 MiB of memory
}

void pmm_setFrameCount(memory_entry_t* memmap) {
    uint64_t memory_size = 0;
    for (uint32_t i = 0; i < 128; i++) {
        if (memmap[i].length == 0) continue;
        uint64_t memorySize = memmap[i].base + memmap[i].length;
        if (memory_size < memorySize) memory_size = memorySize; 
    }
    if (memory_size > 0x100000000ULL) memory_size = 0x100000000ULL; // cap at 4 GiB
    FrameCount = (memory_size + PMM_FRAME_SIZE - 1) / PMM_FRAME_SIZE;
}

void pmm_reserve(uint64_t base, uint64_t length) {
    uint64_t start_frame = base / 0x1000;
    uint64_t end_frame = (base + length + 0xFFF) / 0x1000;

    if (start_frame >= PMM_FRAME_COUNT) return;
    if (end_frame > PMM_FRAME_COUNT) end_frame = PMM_FRAME_COUNT;

    for (uint64_t frame = start_frame; frame < end_frame; frame++) {
        if (pmm_get_frame_status(frame) == PMM_RESERVED) continue; // already reserved, don't double count
        pmm_set_frame_status(frame, PMM_RESERVED);
        FreeFrameCount--;
        ReservedFrameCount++;
    }
}

void pmm_release(uint64_t base, uint64_t length) {
    uint64_t start_frame = (base + 0xFFF) / 0x1000;
    uint64_t end_frame = (base + length) / 0x1000;

    if (start_frame >= PMM_FRAME_COUNT) return;
    if (end_frame > PMM_FRAME_COUNT) end_frame = PMM_FRAME_COUNT;

    for (uint64_t frame = start_frame; frame < end_frame; frame++) {
        if (pmm_get_frame_status(frame) == PMM_FREE) continue; // already free, don't double count
        pmm_set_frame_status(frame, PMM_FREE);
        FreeFrameCount++;
        ReservedFrameCount--;
    }
}

void* pmm_alloc(void) {
    for (uint32_t frame = 0; frame < FrameCount; frame++) {
        if (pmm_get_frame_status(frame) == PMM_FREE) {
            pmm_set_frame_status(frame, PMM_RESERVED);
            FreeFrameCount--;
            ReservedFrameCount++;
            return (void*)(frame * 0x1000);
        }
    }
    return nullptr; // no free frames available
}

void pmm_free(void* frame) {
    if (frame == nullptr) return;
    uint32_t frame_number = (uint32_t)((uintptr_t)frame / 0x1000);
    if (frame_number >= FrameCount) return;
    if (pmm_get_frame_status(frame_number) == PMM_FREE) return; // double free, ignore
    pmm_set_frame_status(frame_number, PMM_FREE);
    FreeFrameCount++;
    ReservedFrameCount--;
}

uint8_t pmm_get_frame_status(uint32_t frame) {
    uint64_t byte_index = frame / 8;
    uint8_t bit_index = frame % 8;
    return (PMMBitMap[byte_index] >> bit_index) & 0x01;
}

void pmm_set_frame_status(uint32_t frame, uint8_t status) {
    uint64_t byte_index = frame / 8;
    uint8_t bit_index = frame % 8;
    if (status == PMM_RESERVED) PMMBitMap[byte_index] |= (1 << bit_index);
    else PMMBitMap[byte_index] &= ~(1 << bit_index);
}