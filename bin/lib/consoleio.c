#include "consoleio.h"
#include "inline.h"

#define COM1 0x3F8

static int COM1_ENABLED = 0;

volatile framebuffer_t* FRAMEBUFFER = (framebuffer_t*)(0);

void init_consoleio(framebuffer_t* framebuffer) {
    FRAMEBUFFER = framebuffer;
}

uint8_t ValidateVBE() {
    if (FRAMEBUFFER == (framebuffer_t*)(0)) return 0; // not initialized
    if (FRAMEBUFFER->address == 0) return 0; // no framebuffer
    if (FRAMEBUFFER->bpp != 32) return 0; // only support 32-bit color depth
    return 1;
}

void debug_itox(uint64_t value, uint8_t size) {
    if (size == 8) {
        debug_print("0x");
        for (int i = 0; i < 2; i++) {
            uint8_t nibble = (value >> (4 * (1 - i))) & 0x0F;
            char c = (nibble < 10) ? ('0' + nibble) : ('A' + (nibble - 10));
            char buffer[2] = {c, '\0'};
            debug_print(buffer);
        }
    }
    else if (size == 32) {
        debug_print("0x");
        for (int i = 0; i < 8; i++) {
            uint8_t nibble = (value >> (28 - (i * 4))) & 0x0F;
            char c = (nibble < 10) ? ('0' + nibble) : ('A' + (nibble - 10));
            char buffer[2] = {c, '\0'};
            debug_print(buffer);
        }
    }
    else if (size == 64) {
        debug_print("0x");
        for (int i = 0; i < 16; i++) {
            uint8_t nibble = (value >> (60 - (i * 4))) & 0x0F;
            char c = (nibble < 10) ? ('0' + nibble) : ('A' + (nibble - 10));
            char buffer[2] = {c, '\0'};
            debug_print(buffer);
        }
    }
    else return;
}

void debug_itoa(uint64_t value) {
    char buffer[21]; // enough to hold 64-bit integer
    int i = 20;
    buffer[i] = '\0';
    if (value == 0) {
        buffer[--i] = '0';
    } else {
        while (value > 0 && i > 0) {
            buffer[--i] = '0' + (value % 10);
            value /= 10;
        }
    }
    debug_print(&buffer[i]);
}

void console_putp(coord_t coord, pixel_t color) {
    uint32_t width = FRAMEBUFFER->width;
    uint32_t height = FRAMEBUFFER->height;
    if (coord.x >= width || coord.y >= height) return; // out of bounds
    uint32_t* framebuffer = (uint32_t*)(FRAMEBUFFER->address);
    uint32_t pixelValue = (color.r << 16) | (color.g << 8) | color.b;
    uint32_t location = coord.y * (FRAMEBUFFER->pitch / 4) + coord.x;
    framebuffer[location] = pixelValue;
}

int isCOM1TransmitEmpty() {
    return inb(COM1 + 5) & 0x20;
}

static inline void debug_putc(char c) {
    if (COM1_ENABLED == 0) outb(0xE9, c);
    else {
        while (isCOM1TransmitEmpty() == 0);
        outb(COM1, c);
    }
}

void debug_print(const char* str) {
    int i = 0;
    while (str[i] != '\0') {
        debug_putc(str[i++]);
    }
}

int COM1_INIT(void) {
    outb(COM1 + 1, 0x00); // Disable interrupts
    outb(COM1 + 3, 0x80); // Enable Divisor Latch Access Bit
    outb(COM1 + 0, 0x03); // Set divisor to 3 (low byte)
    outb(COM1 + 1, 0x00); // above high byte
    outb(COM1 + 3, 0x03); // Disable Divisor Latch Access Bit,
                          // Set params to 8 bits, no parity, one stop bit
    outb(COM1 + 2, 0xC7); // FIFO enable, 14 byte interrupt trigger level, no DMA,
                          // clear transmit and receive FIFO
    outb(COM1 + 4, 0x0B); // IRQs enabled, RTS/DSR set
    outb(COM1 + 4, 0x1E); // Set in loopback mode, test Out1/Out2, RTS enable, DTR disable
                          // (osdev says this is to test the serial chip)
    outb(COM1 + 0, 0xAE); // Test serial chip (send 0xAE and check if received)

    if (inb(COM1 + 0) != 0xAE) {
        return 1; // serial port test failed
    }

    outb(COM1 + 4, 0x0F); // Set normal operation mode, enable IRQs, RTS/DSR set
    COM1_ENABLED = 1;
    return 0; // serial port test passed
}

void console_putchar(char c, coord_t coord, pixel_t color) {
    uint128_t glyph = CP437[c];
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 8; col++) {
            if (row < 8) {
                if (glyph.upper & (1ULL << (63 - (row * 8 + col)))) {
                    coord_t pixelCoord = {coord.x + col, coord.y + row};
                    console_putp(pixelCoord, color);
                }
                else {
                    coord_t pixelCoord = {coord.x + col, coord.y + row};
                    pixel_t black = {0, 0, 0};
                    console_putp(pixelCoord, black);
                }
            }
            else {
                if (glyph.lower & (1ULL << (63 - ((row - 8) * 8 + col)))) {
                    coord_t pixelCoord = {coord.x + col, coord.y + row};
                    console_putp(pixelCoord, color);
                }

                else {
                    coord_t pixelCoord = {coord.x + col, coord.y + row};
                    pixel_t black = {0, 0, 0};
                    console_putp(pixelCoord, black);
                }
            }
        }
    }
}