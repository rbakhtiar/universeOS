
CXX       := g++
CC        := gcc
NASM      := nasm
RUSTC     := rustc
XORRISO   := xorriso

BUILD     := build
ISO_ROOT  := $(BUILD)/iso_root

KERNEL    := $(BUILD)/kernel.elf
ISO       := $(BUILD)/universeOS.iso

CPP_SRC   := kernel/kernel.cpp
ASM_SRC   := kernel/arch.asm
RUST_SRC  := kernel/rust_core.rs

CPP_OBJ   := $(BUILD)/kernel.o
ASM_OBJ   := $(BUILD)/arch.o
RUST_OBJ  := $(BUILD)/rust_core.o

LIMINE_DIR := limine-binary
LIMINE     := $(LIMINE_DIR)/limine

CXXFLAGS := \
	-std=c++20 \
	-O2 \
	-Wall \
	-Wextra \
	-ffreestanding \
	-fno-exceptions \
	-fno-rtti \
	-fno-stack-protector \
	-fno-pic \
	-fno-pie \
	-fno-threadsafe-statics \
	-fno-use-cxa-atexit \
	-m64 \
	-mcmodel=kernel \
	-mno-red-zone \
	-I kernel

RUSTFLAGS := \
	--target x86_64-unknown-none \
	-C opt-level=2 \
	-C panic=abort \
	-C relocation-model=static \
	-C code-model=kernel

LDFLAGS := \
	-nostdlib \
	-static \
	-no-pie \
	-Wl,--build-id=none \
	-Wl,-z,max-page-size=0x1000 \
	-Wl,-T,kernel/linker.ld

.PHONY: all clean iso check

all: $(ISO)

$(BUILD):
	mkdir -p $(BUILD)

$(CPP_OBJ): $(CPP_SRC) kernel/mouse.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(CPP_SRC) -o $(CPP_OBJ)

$(ASM_OBJ): $(ASM_SRC) | $(BUILD)
	$(NASM) -f elf64 $(ASM_SRC) -o $(ASM_OBJ)

$(RUST_OBJ): $(RUST_SRC) | $(BUILD)
	$(RUSTC) $(RUSTFLAGS) --crate-type lib --emit=obj $(RUST_SRC) -o $(RUST_OBJ)

$(KERNEL): $(CPP_OBJ) $(ASM_OBJ) $(RUST_OBJ)
	$(CXX) $(LDFLAGS) \
		$(CPP_OBJ) \
		$(ASM_OBJ) \
		$(RUST_OBJ) \
		-lgcc \
		-o $(KERNEL)

check:
	@test -f $(KERNEL) || (echo "Kernel ELF is missing"; exit 1)
	@test -f boot/limine.conf || (echo "boot/limine.conf is missing"; exit 1)
	@test -f $(LIMINE_DIR)/limine-bios.sys || (echo "Limine BIOS files are missing"; exit 1)
	@test -f $(LIMINE_DIR)/limine-bios-cd.bin || (echo "Limine BIOS CD image is missing"; exit 1)
	@test -f $(LIMINE_DIR)/limine-uefi-cd.bin || (echo "Limine UEFI CD image is missing"; exit 1)

iso: $(ISO)

$(ISO): $(KERNEL)
	mkdir -p $(ISO_ROOT)/boot/limine

	cp $(KERNEL) $(ISO_ROOT)/boot/kernel.elf
	cp boot/limine.conf $(ISO_ROOT)/boot/limine/limine.conf

	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_ROOT)/boot/limine/

	$(XORRISO) -as mkisofs \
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

	$(LIMINE) bios-install $(ISO)

	@echo ""
	@echo "=================================="
	@echo "       UniverseOS ISO READY"
	@echo "=================================="
	@echo "Output: $(ISO)"

clean:
	rm -rf $(BUILD)
