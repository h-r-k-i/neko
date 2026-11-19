#ifndef CONSOLEIO_H
#define CONSOLEIO_H

#include <stdint.h>
#include "sbl.h"

static VBEModeInfoBlock* CONSOLEIO_H_VBE_MIB = (VBEModeInfoBlock*)(0);

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} pixel_t;

typedef struct {
    uint16_t x;
    uint16_t y;
} coord_t;

void init_consoleio(VBEModeInfoBlock* vbeMib);
void console_putp(coord_t coord, pixel_t color);

#endif // CONSOLEIO_H