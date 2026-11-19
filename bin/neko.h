#ifndef NEKO_H
#define NEKO_H

#define NEKO_MAGIC 0x4F4B454E // "NEKO", SBL checksum
#define MULTIBOOT 0x1BADB002 // multiboot magic number

void halt();

#endif // NEKO_H