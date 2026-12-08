/*******************************************************************************************
 * 
 * FILENAME:    ./bin/include/pic.hpp
 * NAME:        SBL, Stage 3 || PIC reprogrammer header.
 * DESCRIPTION: stolen from OSDev like you should with everything else.
 *              
 * AUTHOR:      Renee Innogen Graves, Haruki Media Group
 * DATE:        8 December 2026
 * COPYRIGHT:   Haruki Media Group.
 * LICENSE:     MIT License (./LICENSE)
 *******************************************************************************************/

#ifndef PIC_HPP
#define PIC_HPP

#include <stdint.h>
#include "inline.h"

#define PIC1 0x20
#define PIC2 0xA0
#define PIC1_COMMAND PIC1
#define PIC1_DATA (PIC1 + 1)
#define PIC2_COMMAND PIC2
#define PIC2_DATA (PIC2 + 1)

#define PIC_EOI 0x20

#define ICW1_ICW4 0x01
#define ICW1_SINGLE 0x02
#define ICW1_INTERVAL4 0x04
#define ICW1_LEVEL 0x08
#define ICW1_INIT 0x10

#define ICW4_8086 0x01
#define ICW4_AUTO 0x02
#define ICW4_BUF_SLAVE 0x08
#define ICW4_BUF_MASTER 0x0C
#define ICW4_SFNM 0x10

#define CASCADE_IRQ 2

#define PIC_READ_IRR 0x0A
#define PIC_READ_ISR 0x0B

void PIC_sendEOI(uint8_t irq);
void PIC_remap(int offset1, int offset2);
void PIC_disable(void);
void IRQ_set_mask(uint8_t irq_line);
void IRQ_clear_mask(uint8_t irq_line);
static uint16_t PIC_get_irq_reg(int ocw3);
uint16_t PIC_get_irr(void);
uint16_t PIC_get_isr(void);

#endif // PIC_HPP