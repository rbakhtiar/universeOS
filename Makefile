
CXX := x86_64-elf-g++
CC := x86_64-elf-gcc
LD := x86_64-elf-g++
NASM := nasm
RUSTC := rustc

BUILD := build
ISO_ROOT := $(BUILD)/iso_root

KERNEL := $(BUILD)/kernel.elf
ISO := $(BUILD)/universeOS.iso

LIMINE_DIR := limine-binary

CPP_SRC := kernel/kernel.cpp
ASM_SRC := kernel/arch.asm
RUST_SRC := kernel/rust_core.rs

CPP_OBJ := $(BUILD)/kernel.o
ASM_OBJ := $(BUILD)/arch.o
RUST_OBJ := $(BUILD)/rust_core.o

CXXFLAGS := \
	-std=c++20 \
	-ffreestanding \
	-fno-exceptions \
	-fno-rtti \
	-fno-stack-protector \
	-fno-pic \
	-fno-pie \
	-mno-red-zone \
	-mcmodel=kernel \
	-mno-mmx \
	-mno-sse \
	-mno-sse2 \
	-Wall \
	-Wextra \
	-O2

RUSTFLAGS := \
	--edition=2021 \
	--crate-type=lib \
	--emit=obj \
	--target x86_64-unknown-none \
	-C panic=abort \
	-C opt-level=2

LDFLAGS := \
	-T kernel/linker.ld \
	-nostdlib \
	-static \
	-no-pie \
	-Wl,-z,max-page-size=0x1000

.PHONY: all clean iso kernel

all: iso

kernel: $(KERNEL)

$(BUILD):
	mkdir -p $(BUILD)

$(CPP_OBJ): $(CPP_SRC) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ASM_OBJ): $(ASM_SRC) | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(RUST_OBJ): $(RUST_SRC) | $(BUILD)
	$(RUSTC) $(RUSTFLAGS) -o $@ $<

$(KERNEL): $(CPP_OBJ) $(ASM_OBJ) $(RUST_OBJ)
	$(LD) $(CXXFLAGS) $(LDFLAGS) \
		$(ASM_OBJ) \
		$(CPP_OBJ) \
		$(RUST_OBJ) \
		-o $@

iso: $(KERNEL)
	rm -rf $(ISO_ROOT)
	mkdir -p $(ISO_ROOT)/boot
	cp $(KERNEL) $(ISO_ROOT)/boot/kernel.elf
	cp boot/limine.conf $(ISO_ROOT)/limine.conf
	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_ROOT)/boot/
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_ROOT)/boot/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_ROOT)/boot/

	xorriso -as mkisofs \
		-b boot/limine-bios-cd.bin \
		-no-emul-boot \
		-boot-load-size 4 \
		-boot-info-table \
		--efi-boot boot/limine-uefi-cd.bin \
		-efi-boot-part \
		--efi-boot-image \
		--protective-msdos-label \
		$(ISO_ROOT) \
		-o $(ISO)

	$(LIMINE_DIR)/limine bios-install $(ISO)

clean:
	rm -rf $(BUILD)
