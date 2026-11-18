# Neko kernel, built standalone (no bootloader).
#
# The kernel is a 32-bit Multiboot ELF, so QEMU can load it directly with
# -kernel. No disk image, no s1/s2/s3.

CROSS = ~/opt/cross/bin/x86_64-elf-
CC    = $(CROSS)gcc
LD    = $(CROSS)ld

GCC_INC = /home/renee/opt/cross/bin/lib/gcc/x86_64-elf/15.2.0/include

KERNEL_CFLAGS = -ffreestanding -O2 -Wall -Wextra \
                -fno-stack-protector -fno-pie -fno-pic \
                -fno-omit-frame-pointer -mno-red-zone \
                -m32 -mgeneral-regs-only -I$(GCC_INC)
KERNEL_LDFLAGS = -m elf_i386 -nostdlib

BUILD_BIN = build

KERNEL_C   = $(wildcard ./bin/*.c)
KERNEL_ASM = $(wildcard ./bin/*.s)
KERNEL_LD  = ./bin/neko.ld

# nekotest.s holds _start and the Multiboot header, so link it first.
KERNEL_OBJS = $(patsubst ./bin/%.s,./$(BUILD_BIN)/%.o,$(KERNEL_ASM)) \
              $(patsubst ./bin/%.c,./$(BUILD_BIN)/%.c.o,$(KERNEL_C))

KERNEL_BIN = $(BUILD_BIN)/kernel.elf

QEMU       = qemu-system-x86_64
QEMU_FLAGS = -kernel $(KERNEL_BIN) -serial stdio -no-reboot

all: $(KERNEL_BIN)

$(BUILD_BIN):
	mkdir -p $(BUILD_BIN)

./$(BUILD_BIN)/%.o: ./bin/%.s | $(BUILD_BIN)
	nasm -f elf32 $< -o $@

./$(BUILD_BIN)/%.c.o: ./bin/%.c | $(BUILD_BIN)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(KERNEL_BIN): $(KERNEL_OBJS) $(KERNEL_LD)
	$(LD) $(KERNEL_LDFLAGS) -T $(KERNEL_LD) -Map=$(BUILD_BIN)/kernel.map -o $@ $(KERNEL_OBJS)

# Check the Multiboot header is valid (needs grub-file; optional).
check: $(KERNEL_BIN)
	grub-file --is-x86-multiboot $(KERNEL_BIN) && echo "multiboot OK"

run: $(KERNEL_BIN)
	$(QEMU) $(QEMU_FLAGS) -m 6G -d int,cpu_reset -D qemu.log -cpu host -accel kvm

debug: $(KERNEL_BIN)
	$(QEMU) $(QEMU_FLAGS) -s -S -m 1G -accel kvm -cpu host,+rdrand

clean:
	rm -rf $(BUILD_BIN) *.o *.bin *.elf *.img qemu.log

.PHONY: all check run debug clean
