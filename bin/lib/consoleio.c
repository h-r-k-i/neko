#include "consoleio.h"


void init_consoleio(VBEModeInfoBlock* vbeMib) {
    CONSOLEIO_H_VBE_MIB = vbeMib;
}

uint8_t ValidateVBE() {
    if (CONSOLEIO_H_VBE_MIB == (VBEModeInfoBlock*)(0)) return 0; // not initialized
    if (CONSOLEIO_H_VBE_MIB->FramebufferAddress == 0) return 0; // no framebuffer
    if (CONSOLEIO_H_VBE_MIB->bpp != 32) return 0; // only support 32-bit color depth
    return 1;
}

void console_putp(coord_t coord, pixel_t color) {
    uint32_t width = CONSOLEIO_H_VBE_MIB->Width;
    uint32_t height = CONSOLEIO_H_VBE_MIB->Height;
    if (coord.x >= width || coord.y >= height) return; // out of bounds
    uint32_t* framebuffer = (uint32_t*)(CONSOLEIO_H_VBE_MIB->FramebufferAddress);
    uint32_t pixelValue = (color.r << 16) | (color.g << 8) | color.b;
    uint32_t location = coord.y * (CONSOLEIO_H_VBE_MIB->Pitch / 4) + coord.x;
    framebuffer[location] = pixelValue;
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
            }
            else {
                if (glyph.lower & (1ULL << (63 - ((row - 8) * 8 + col)))) {
                    coord_t pixelCoord = {coord.x + col, coord.y + row};
                    console_putp(pixelCoord, color);
                }
            }
        }
    }
}