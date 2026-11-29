
CXX := clang++
CC := clang
NASM := nasm
HOST_CC := cc

BUILD := build
INCLUDE := $(BUILD)/include
ISO_ROOT := $(BUILD)/iso_root

KERNEL := $(BUILD)/kernel.elf
ISO := $(BUILD)/universeOS.iso

LIMINE_DIR := limine-binary
LIMINE_TARBALL := limine-binary.tar.gz

TARGET := --target=x86_64-unknown-none-elf

COMMON_FLAGS := \
	$(TARGET) \
	-ffreestanding \
	-fno-stack-protector \
	-fno-pic \
	-mno-red-zone \
	-mcmodel=kernel \
	-mno-mmx \
	-mno-sse \
	-mno-sse2 \
	-Wall -Wextra \
	-O2 \
	-I$(INCLUDE)

CXXFLAGS := $(COMMON_FLAGS) \
	-std=c++20 \
	-fno-exceptions \
	-fno-rtti \
	-fno-builtin

CFLAGS := $(COMMON_FLAGS) \
	-std=c11 \
	-fno-builtin

LDFLAGS := \
	$(TARGET) \
	-fuse-ld=lld \
	-nostdlib \
	-static \
	-Wl,-T,kernel/linker.ld \
	-Wl,-z,max-page-size=0x1000 \
	-Wl,--build-id=none

KERNEL_OBJECTS := \
	$(BUILD)/kernel.o \
	$(BUILD)/memory.o \
	$(BUILD)/memory_ops.o \
	$(BUILD)/panic.o \
	$(BUILD)/console.o \
	$(BUILD)/interrupts.o \
	$(BUILD)/runtime.o \
	$(BUILD)/arch.o

.PHONY: all iso clean distclean

all: iso

iso: $(ISO)

$(BUILD):
	mkdir -p $(BUILD)

$(INCLUDE)/limine.h: | $(BUILD)
	mkdir -p $(INCLUDE)
	curl -fL https://raw.githubusercontent.com/Limine-Bootloader/limine-protocol/trunk/include/limine.h -o $@

$(BUILD)/kernel.o: kernel/kernel.cpp $(INCLUDE)/limine.h | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/memory.o: kernel/memory.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/memory_ops.o: kernel/memory_ops.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/panic.o: kernel/panic.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/console.o: kernel/console.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/interrupts.o: kernel/interrupts.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/runtime.o: system/runtime.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/arch.o: kernel/arch.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(KERNEL): $(KERNEL_OBJECTS) kernel/linker.ld
	$(CXX) $(LDFLAGS) $(KERNEL_OBJECTS) -o $@

$(LIMINE_TARBALL):
	curl -fL https://github.com/Limine-Bootloader/Limine/releases/latest/download/limine-binary.tar.gz -o $@

$(LIMINE_DIR)/limine: $(LIMINE_TARBALL)
	rm -rf $(LIMINE_DIR)
	tar -xf $(LIMINE_TARBALL)
	$(MAKE) -C $(LIMINE_DIR) CC=$(HOST_CC)

$(ISO): $(KERNEL) $(LIMINE_DIR)/limine boot/limine.conf
	rm -rf $(ISO_ROOT)
	mkdir -p $(ISO_ROOT)/boot/limine
	mkdir -p $(ISO_ROOT)/EFI/BOOT

	cp $(KERNEL) $(ISO_ROOT)/boot/kernel.elf
	cp boot/limine.conf $(ISO_ROOT)/boot/limine/limine.conf

	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/BOOTX64.EFI $(ISO_ROOT)/EFI/BOOT/

	xorriso -as mkisofs \
		-R -r -J \
		-b boot/limine/limine-bios-cd.bin \
		-no-emul-boot \
		-boot-load-size 4 \
		-boot-info-table \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part \
		--efi-boot-image \
		--protective-msdos-label \
		$(ISO_ROOT) \
		-o $(ISO)

	$(LIMINE_DIR)/limine bios-install $(ISO)

clean:
	rm -rf $(BUILD) *.iso

distclean: clean
	rm -rf $(LIMINE_DIR) $(LIMINE_TARBALL)
