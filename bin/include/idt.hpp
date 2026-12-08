#ifndef IDT_HPP
#define IDT_HPP

// i'm not including the fucking comment block idec anymore fuck all yall kys

#include <stdint.h>

extern void (* const isr_table[256])(void);

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t resb1;
    uint8_t typeattr;
    uint16_t offset_high;
} IDTDescriptor;

static_assert(sizeof(IDTDescriptor) == 8, "IDTDescriptor size is not 8 bytes");

typedef struct __attribute__((packed)) {
    uint16_t size;
    uint32_t offset;
} IDTR;

static_assert(sizeof(IDTR) == 6, "IDTR size is not 6 bytes");

static IDTDescriptor* IDT = (IDTDescriptor*)(0x0000); // yeah FUCK THE IVT

typedef struct __attribute__((packed)) {
    uint32_t edi, esi, ebp, esp;
    uint32_t ebx, edx, ecx, eax;
    uint32_t interrupt, code;
    uint32_t eip, cs, eflags;
} ExceptionFrame;

enum KernelPanicState {
    PANIC_DEBUG = 0x00,
    VH_UNSUPPORTED = 0x01,
    VH_BADHEAD = 0x02,
    VH_STUPIDSTATE = 0x03,
    BM_UNSUPPORTED = 0x04,
    BM_STUPIDSTATE = 0x05,
    BM_BADMAGIC = 0x06,
    BM_BADSIZE = 0x07,
    FM_UNSUPPORTED = 0x08,
    FM_BADSTATE = 0x09,
    FM_CPUID_FAILURE = 0x0A,
    FW_UNSUPPORTED = 0x0B,
    FW_BADSTATE = 0x0C,
    FW_NONE = 0x0D,
    FW_BADMAGIC = 0x0E,
    FB_UNSUPPORTED = 0x0F,
    FB_BADSTATE = 0x10,
    FB_BADMAGIC = 0x11,
    FB_BADSIZE = 0x12,
    FB_AGECONCERN = 0x13,
    PANIC_UNKNOWN = 0xFE,
    PANIC_IMPOSSIBLE = 0xFF,
    COM1_INIT_FAIL = 0x100,
    NO_LONG_MODE = 0x101,
    ARCC_GENERIC_ERROR = 0x200,
    ARCC_PRELIM_MAPFAIL = 0x201,
    ARCC_PRELIM_CPUFAIL = 0x202,
    ARCC_PRELIM_DISPLAYFAIL = 0x203
};

static_assert(sizeof(ExceptionFrame) == sizeof(uint32_t) * 13, "ExceptionFrame size is not 52 bytes");

void Exception(ExceptionFrame* frame);
void IDTInit(void);

#endif // IDT_HPP