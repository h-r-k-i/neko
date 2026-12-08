#include "idt.hpp"
#include "consoleio.h"

#define GATE_TYPE_TASK          0x05
#define GATE_TYPE_INTERRUPT16   0x06
#define GATE_TYPE_TRAP16        0x07
#define GATE_TYPE_INTERRUPT32   0x0E
#define GATE_TYPE_TRAP32        0x0F

#define IDT_RING0   0x00
#define IDT_RING1   0x20
#define IDT_RING2   0x40
#define IDT_RING3   0x60

#define IDT_PRESENT 0x80

void SetIDTEntry(uint8_t vector, uint32_t offset, uint8_t attribute) {
    IDT[vector].offset_low = offset & 0xFFFF;
    IDT[vector].offset_high = (offset >> 16) & 0xFFFF;
    IDT[vector].resb1 = 0;
    IDT[vector].selector = 0x08;
    IDT[vector].typeattr = attribute;
}

void IDTInit(void) {
    for (uint16_t i = 0; i < 256; i++) SetIDTEntry(i, (uint32_t)isr_table[i], IDT_PRESENT | IDT_RING0 | GATE_TYPE_INTERRUPT32);
    IDTR idtr;
    idtr.size = sizeof(IDTDescriptor) * 256 - 1;
    idtr.offset = (uint32_t)IDT;
    asm volatile("lidt %0" : : "m"(idtr));
}

void panic(ExceptionFrame* frame) {
    debug_print("Panic output screen (RS232)\n\r\n");
    debug_print("Neko has encountered an unrecoverable state and cannot continue execution!\n\r\n");
    debug_print("Region: Prekernel\n\r");
    debug_print("Type: ");

    switch (frame->interrupt) {
        case 0x00: debug_print("Divide error (#DE)\n\r"); break;
        case 0x01: debug_print("Unhandled debug exception (#DB)\n\r"); break;
        case 0x02: debug_print("Unhandled NMI\n\r"); break;
        case 0x03: debug_print("Unhandled breakpoint (#BP)\n\r"); break;
        case 0x04: debug_print("Integer overflow (#OF)\n\r"); break;
        case 0x05: debug_print("Bound range exceeded (#BR)\n\r"); break;
        case 0x06: debug_print("Invalid opcode (#UD)\n\r"); break;
        case 0x07: debug_print("Device not available (#NM)\n\r"); break;
        case 0x08: debug_print("Double fault (#DF)\n\r"); break;
        case 0x09: debug_print("Coprocessor segment overrun (#MP)\n\r"); break;
        case 0x0A: debug_print("Invalid TSS (#TS)\n\r"); break;
        case 0x0B: debug_print("Segment not present (#NP)\n\r"); break;
        case 0x0C: debug_print("Stack-segment fault (#SS)\n\r"); break;
        case 0x0D: debug_print("General protection fault (#GP)\n\r"); break;
        case 0x0E: debug_print("Page fault (#PF)\n\r"); break;
        case 0x0F: debug_print("Reserved exception (deadass how tf)\n\r"); break;
        case 0x10: debug_print("x87 FPU floating-point error (#MF)\n\r"); break;
        case 0x11: debug_print("Alignment check (#AC)\n\r"); break;
        case 0x12: debug_print("Machine check (#MC) (this means yo hardware prob fucked)\n\r"); break;
        case 0x13: debug_print("SIMD floating-point exception (#XM)\n\r"); break;
        case 0x14: debug_print("Virtualization exception (#VE)\n\r"); break;
        case 0x15: debug_print("Control protection exception (#CP)\n\r"); break;
        case 0x16: case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1F:
            debug_print("Reserved exception (deadass how tf)\n\r");
            break;
        case 0x1C: debug_print("Unhandled hypervisor injection exception (#HV)\n\r"); break;
        case 0x1D: debug_print("VMM communication exception (#VC)\n\r"); break;
        case 0x1E: debug_print("Security exception (#SX)\n\r"); break;
        case 0x20: debug_print("Unhandled programmable interrupt timer interrupt\n\r"); break;
        case 0x21: debug_print("Unhandled keyboard interrupt\n\r"); break;
        case 0x22: debug_print("Unhandled cascade interrupt (this should not normally appear)\n\r"); break;
        case 0x23: debug_print("Unhandled COM2 interrupt\n\r"); break;
        case 0x24: debug_print("Unhandled COM1 interrupt\n\r"); break;
        case 0x25: debug_print("Unhandled LPT2 interrupt\n\r"); break;
        case 0x26: debug_print("Unhandled IDE 0 / floppy disk interrupt\n\r"); break;
        case 0x27: debug_print("Unhandled LPT 1 interrupt or a spurious interrupt\n\r"); break;
        case 0x28: debug_print("Unhandled CMOS RTC interrupt\n\r"); break;
        case 0x29: debug_print("Unhandled peripheral interrupt (0x29)\n\r"); break;
        case 0x2A: debug_print("Unhandled peripheral interrupt (0x2A)\n\r"); break;
        case 0x2B: debug_print("Unhandled peripheral interrupt (0x2B)\n\r"); break;
        case 0x2C: debug_print("Unhandled PS/2 mouse interrupt\n\r"); break;
        case 0x2D: debug_print("Unhandled coprocessor interrupt\n\r"); break;
        case 0x2E: debug_print("Unhandled primary ATA drive interrupt\n\r"); break;
        case 0x2F: debug_print("Unhandled secondary ATA drive interrupt\n\r"); break;
        case 0x30:
            debug_print("Erroneous, unrecoverable state detected during prekernel execution (see below for details):\n\r   ");
            switch (frame->eax) {
                case KernelPanicState::PANIC_DEBUG: debug_print("Debug state or bad control flow\n\r"); break;
                case KernelPanicState::VH_UNSUPPORTED: debug_print("Unsupported bootloader structure header detected\n\r"); break;
                case KernelPanicState::VH_BADHEAD: debug_print("Invalid bootloader structure header detected\n\r"); break;
                case KernelPanicState::VH_STUPIDSTATE: debug_print("Bootloader structure header in erroneous state\n\r"); break;
                case KernelPanicState::BM_UNSUPPORTED: debug_print("Unsupported bootloader memory map detected\n\r"); break;
                case KernelPanicState::BM_STUPIDSTATE: debug_print("Bootloader memory map in erroneous state\n\r"); break;
                case KernelPanicState::BM_BADMAGIC: debug_print("Bootloader memory map in invalid state\n\r"); break;
                case KernelPanicState::BM_BADSIZE: debug_print("Bootloader memory map larger than expected\n\r"); break;
                case KernelPanicState::FM_UNSUPPORTED: debug_print("Unsupported bootloader features map detected\n\r"); break;
                case KernelPanicState::FM_BADSTATE: debug_print("Bootloader features map in erroneous state\n\r"); break;
                case KernelPanicState::FM_CPUID_FAILURE: debug_print("Bootloader features map CPUID failure\n\r"); break;
                case KernelPanicState::FW_UNSUPPORTED: debug_print("Unsupported bootloader firmware map detected\n\r"); break;
                case KernelPanicState::FW_BADSTATE: debug_print("Bootloader firmware map in erroneous state\n\r"); break;
                case KernelPanicState::FW_NONE: debug_print("Bootloader firmware map not present (this may not be an error but the kernel threw a panic and I can't exactly say \"nah bro you\'re overreacting\")\n\r"); break;
                case KernelPanicState::FW_BADMAGIC: debug_print("Bootloader firmware map invalid magic\n\r"); break;
                case KernelPanicState::FB_UNSUPPORTED: debug_print("Unsupported bootloader display info block detected\n\r"); break;
                case KernelPanicState::FB_BADSTATE: debug_print("Bootloader display info block in erroneous state\n\r"); break;
                case KernelPanicState::FB_BADMAGIC: debug_print("Bootloader display info block in invalid state\n\r"); break;
                case KernelPanicState::FB_BADSIZE: debug_print("Bootloader display info block larger than expected\n\r"); break;
                case KernelPanicState::FB_AGECONCERN: debug_print("Bootloader display info block is too old\n\r"); break;
                case KernelPanicState::PANIC_UNKNOWN: debug_print("Erroneous error code\n\r"); break;
                case KernelPanicState::PANIC_IMPOSSIBLE: debug_print("Major invariant violation detected\n\r"); break;
                case KernelPanicState::COM1_INIT_FAIL: debug_print("Communication port initialization failure\n\r"); break;
                case KernelPanicState::NO_LONG_MODE: debug_print("CPU does not support long mode, kernel expected to run in long mode\n\r"); break;
                case KernelPanicState::ARCC_GENERIC_ERROR: debug_print("Generic Arc-C bootloader error\n\r"); break;
                case KernelPanicState::ARCC_PRELIM_MAPFAIL: debug_print("Arc-C bootloader memory map not present\n\r"); break;
                case KernelPanicState::ARCC_PRELIM_CPUFAIL: debug_print("Unexpected issue obtaining Arc-C reported CPU features\n\r"); break;
                case KernelPanicState::ARCC_PRELIM_DISPLAYFAIL: debug_print("Unexpected issue obtaining Arc-C reported display info block\n\r"); break;
                default: debug_print("Unknown error code\n\r"); break;
            }
            break;
        default: debug_print("Unknown interrupt\n\r"); break;
    }

    uint8_t inttable[] = {
        0x08, 0x0A, 0x0B, 0x0C, 0x0D,
        0x0E, 0x11, 0x15, 0x1D, 0x1E
    };
    for (uint8_t ittb : inttable) {
        if (frame->interrupt == ittb) {
            debug_print("Error code: ");
            debug_itox(frame->code, 8);
            debug_print("\n\r");
            break;
        }
    }
    debug_print("\n");

    debug_print("Register Frame:\n\r");
    debug_print("    eax: ");
    debug_itox(frame->eax, 32);
    debug_print("   ebx: ");
    debug_itox(frame->ebx, 32);
    debug_print("   ecx: ");
    debug_itox(frame->ecx, 32);
    debug_print("   edx: ");
    debug_itox(frame->edx, 32);
    debug_print("\n\r");
    debug_print("    edi: ");
    debug_itox(frame->edi, 32);
    debug_print("   esi: ");
    debug_itox(frame->esi, 32);
    debug_print("   ebp: ");
    debug_itox(frame->ebp, 32);
    debug_print("   esp: ");
    debug_itox(frame->esp, 32);
    debug_print("\n\r");
    debug_print("    cs:  ");
    debug_itox(frame->cs, 32);
    debug_print("                     eflags: ");
    debug_itox(frame->eflags, 32);
    debug_print("\n\r\n");
    debug_print("Saved instruction pointer: ");
    debug_itox(frame->eip, 32);
    debug_print("\n\r\n");
    debug_print("Peek of stack frame at exception state:\n\r\n");

    uint32_t stackbottom = frame->esp + 0x20;
    uint32_t stacktop = stackbottom + sizeof(uint32_t) * 8 * 8;
    for (uint8_t i = 0; i < 64; i++) {
        if (i % 8 == 0) debug_print("    ");
        debug_itox(((uint32_t*)(stacktop))[i], 32);
        if (i % 8 == 7) debug_print("\n\r");
        else debug_print(" ");
    }

    debug_print("\n\r\n");

    debug_print("Kernel halted\n\r");
    asm("cli"); // disable interrupts
    while (1) { asm("hlt"); }
}

void Exception(ExceptionFrame* frame) {
    debug_print("Exception occurred\n\r");
    panic(frame);
    if (frame->interrupt <= 0x30) panic(frame);
}