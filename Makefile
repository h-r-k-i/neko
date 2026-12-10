# Neko kernel, built standalone (no bootloader).
#
# The kernel is a 32-bit Multiboot ELF, so QEMU can load it directly with
# -kernel. No disk image, no s1/s2/s3.
#
# Everything under ./bin (recursively) is picked up automatically:
#   *.c *.cpp *.s     compiled and linked into the kernel
#   *.h *.hpp *.inc   their directories are added to the include path
#   *.a               linked in as static libraries
# Objects mirror the source tree under ./build, e.g. bin/lib/x.c -> build/lib/x.c.o

CROSS = ~/opt/cross/bin/x86_64-elf-
CC    = $(CROSS)gcc
CXX   = $(CROSS)g++
LD    = $(CROSS)ld

DISK_IMG = os.img
KERNEL_IMG =  kernel.elf

GCC_INC = /home/renee/opt/cross/bin/lib/gcc/x86_64-elf/15.2.0/include

SRC_DIR   = bin
BUILD_BIN = build

KERNEL_LD  = $(SRC_DIR)/neko.ld
KERNEL_BIN = $(BUILD_BIN)/$(KERNEL_IMG)

# ---- source discovery -------------------------------------------------------

KERNEL_C   = $(shell find $(SRC_DIR) -type f -name '*.c')
KERNEL_CPP = $(shell find $(SRC_DIR) -type f -name '*.cpp')
KERNEL_ASM = $(shell find $(SRC_DIR) -type f -name '*.s')
KERNEL_LIB = $(shell find $(SRC_DIR) -type f -name '*.a')

# Every directory under bin that contains a header, plus bin itself.
HEADER_DIRS = $(sort $(SRC_DIR) $(shell find $(SRC_DIR) -type f \
                \( -name '*.h' -o -name '*.hpp' -o -name '*.inc' \) -exec dirname {} \;))
INCLUDES    = $(addprefix -I,$(HEADER_DIRS)) -I$(GCC_INC)

KERNEL_OBJS = $(patsubst $(SRC_DIR)/%,$(BUILD_BIN)/%.o,$(KERNEL_ASM) $(KERNEL_C) $(KERNEL_CPP))
DEPS        = $(KERNEL_OBJS:.o=.d)

# ---- flags ------------------------------------------------------------------

COMMON_FLAGS = -ffreestanding -O2 -Wall -Wextra \
               -fno-stack-protector -fno-pie -fno-pic \
               -fno-omit-frame-pointer -mno-red-zone \
               -m32 -mgeneral-regs-only $(INCLUDES) -MMD -MP

KERNEL_CFLAGS   = $(COMMON_FLAGS)
KERNEL_CXXFLAGS = $(COMMON_FLAGS) -fno-exceptions -fno-rtti -fno-threadsafe-statics
ASFLAGS         = -f elf32 $(addprefix -I,$(addsuffix /,$(HEADER_DIRS)))
KERNEL_LDFLAGS  = -m elf_i386 -nostdlib

QEMU       = qemu-system-x86_64
QEMU_FLAGS = -kernel $(KERNEL_BIN) -serial stdio -no-reboot

# ---- cli variables ----------------------------------------------------------

ifdef MEMSIZE
	QEMU_SIZE := -m $(MEMSIZE)
else
	QEMU_SIZE := -m 6G
endif

# ---- rules ------------------------------------------------------------------

all: $(KERNEL_BIN)

$(BUILD_BIN)/%.s.o: $(SRC_DIR)/%.s
	@mkdir -p $(dir $@)
	nasm $(ASFLAGS) -MD $(@:.o=.d) -MP $< -o $@

$(BUILD_BIN)/%.c.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD_BIN)/%.cpp.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(KERNEL_CXXFLAGS) -c $< -o $@

$(KERNEL_BIN): $(KERNEL_OBJS) $(KERNEL_LIB) $(KERNEL_LD)
	$(LD) $(KERNEL_LDFLAGS) -T $(KERNEL_LD) -Map=$(BUILD_BIN)/kernel.map -o $@ \
		$(KERNEL_OBJS) --start-group $(KERNEL_LIB) --end-group

# Check the Multiboot header is valid (needs grub-file; optional).
check: $(KERNEL_BIN)
	grub-file --is-x86-multiboot $(KERNEL_BIN) && echo "multiboot OK"

port: $(DISK_IMG)
	mcopy -i $(DISK_IMG)@@1048576 $(KERNEL_BIN) ::/BOOT/$(KERNEL_IMG)

run: $(DISK_IMG)
	qemu-system-x86_64 -drive format=raw,file=$(DISK_IMG),if=ide -debugcon stdio -device VGA,edid=on,xres=1920,yres=1080 $(QEMU_SIZE) -d int,cpu_reset -no-reboot -D qemu.log -cpu host -accel kvm

debug: $(DISK_IMG)
	qemu-system-x86_64 -drive format=raw,file=$(DISK_IMG),if=ide -serial stdio -s -S -m 1G -accel kvm -cpu host,+rdrand

# Print what was discovered, handy when something isn't being picked up.
vars:
	@echo "C:        $(KERNEL_C)"
	@echo "C++:      $(KERNEL_CPP)"
	@echo "ASM:      $(KERNEL_ASM)"
	@echo "LIBS:     $(KERNEL_LIB)"
	@echo "INCLUDES: $(HEADER_DIRS)"
	@echo "OBJS:     $(KERNEL_OBJS)"

clean:
	rm -rf $(BUILD_BIN) *.o *.bin *.elf *.img qemu.log

-include $(DEPS)

.PHONY: all check run debug vars clean
