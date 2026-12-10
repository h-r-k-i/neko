#ifndef NEKO_HPP
#define NEKO_HPP

#define NEKO_MAGIC 0x4F4B454E // "NEKO", SBL checksum
#define MULTIBOOT 0x2BADB002 // multiboot magic number

extern char _kernel_start[];
extern char _kernel_end[];

#ifdef __cplusplus
extern "C" {
#endif

void kernel_main(uint32_t magicNumber, uint32_t infoPointer);
void externNekoExcptCPP(uint32_t frame);

#ifdef __cplusplus
}
#endif

void halt();

#endif // NEKO_HPP