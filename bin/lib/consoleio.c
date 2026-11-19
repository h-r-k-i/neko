#include "consoleio.h"


void init_consoleio(VBEModeInfoBlock* vbeMib) {
    CONSOLEIO_H_VBE_MIB = vbeMib;
}

void console_putp(coord_t coord, pixel_t color) {
    if (CONSOLEIO_H_VBE_MIB == (VBEModeInfoBlock*)(0)) return; // not initialized
    if (CONSOLEIO_H_VBE_MIB->FramebufferAddress == 0) return; // no framebuffer
    if (CONSOLEIO_H_VBE_MIB->bpp != 32) return; // only support 32-bit color depth
    uint32_t* framebuffer = (uint32_t*)(CONSOLEIO_H_VBE_MIB->FramebufferAddress);
    uint32_t width = CONSOLEIO_H_VBE_MIB->Width;
    uint32_t height = CONSOLEIO_H_VBE_MIB->Height;
    if (coord.x >= width || coord.y >= height) return; // out of bounds
    uint32_t pixelValue = (color.r << 16) | (color.g << 8) | color.b;
    uint32_t location = coord.y * CONSOLEIO_H_VBE_MIB->Pitch + coord.x * CONSOLEIO_H_VBE_MIB->bpp;
    framebuffer[location] = pixelValue;
}