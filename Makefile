
CXX      := g++
CC       := gcc
NASM     := nasm
RUSTC    := rustc
XORRISO  := xorriso
CURL     := curl

BUILD    := build
INCLUDE  := $(BUILD)/include
ISO_ROOT := $(BUILD)/iso_root

LIMINE_DIR := limine-binary
LIMINE     := $(LIMINE_DIR)/limine
LIMINE_HEADER := $(INCLUDE)/limine.h

KERNEL := $(BUILD)/kernel.elf
ISO    := $(BUILD)/universeOS.iso

CPP_SRC  := kernel/kernel.cpp
CPU_SRC  := kernel/arch/x86_64/cpu.cpp
IDT_SRC  := kernel/arch/x86_64/idt.cpp
VMM_SRC  := kernel/arch/x86_64/vmm.cpp
HEAP_SRC := kernel/mm/heap.cpp
TIMER_SRC := kernel/arch/x86_64/timer.cpp
ACPI_SRC := kernel/arch/x86_64/acpi.cpp
APIC_SRC := kernel/arch/x86_64/apic.cpp
ASM_SRC  := kernel/arch.asm
RUST_SRC := kernel/rust_core.rs

CPP_OBJ  := $(BUILD)/kernel.o
CPU_OBJ  := $(BUILD)/cpu.o
IDT_OBJ  := $(BUILD)/idt.o
VMM_OBJ  := $(BUILD)/vmm.o
HEAP_OBJ := $(BUILD)/heap.o
TIMER_OBJ := $(BUILD)/timer.o
ACPI_OBJ := $(BUILD)/acpi.o
APIC_OBJ := $(BUILD)/apic.o
ASM_OBJ  := $(BUILD)/arch.o
RUST_OBJ := $(BUILD)/rust_core.o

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
	-mgeneral-regs-only \
	-fno-use-cxa-atexit \
	-m64 \
	-mcmodel=kernel \
	-mno-red-zone \
	-I$(INCLUDE) \
	-Ikernel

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

.PHONY: all clean iso check verify pci-test storage-test

all: verify

$(BUILD):
	mkdir -p $(BUILD)

$(INCLUDE): | $(BUILD)
	mkdir -p $(INCLUDE)

# Find the Limine header or download the matching protocol header.
$(LIMINE_HEADER): | $(INCLUDE)
	@if [ -f "$(LIMINE_DIR)/limine.h" ]; then \
		cp "$(LIMINE_DIR)/limine.h" "$@"; \
	elif [ -f "$(LIMINE_DIR)/include/limine.h" ]; then \
		cp "$(LIMINE_DIR)/include/limine.h" "$@"; \
	else \
		$(CURL) -fL \
		https://raw.githubusercontent.com/limine-bootloader/limine/v8.x/limine.h \
		-o "$@"; \
	fi

$(CPP_OBJ): $(CPP_SRC) kernel/pci.hpp kernel/mouse.hpp kernel/pmm.hpp kernel/arch/x86_64/cpu.hpp kernel/arch/x86_64/vmm.hpp kernel/mm/heap.hpp kernel/arch/x86_64/timer.hpp kernel/arch/x86_64/acpi.hpp kernel/arch/x86_64/apic.hpp $(LIMINE_HEADER) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(CPP_SRC) -o $(CPP_OBJ)

$(CPU_OBJ): $(CPU_SRC) kernel/arch/x86_64/cpu.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(CPU_SRC) -o $(CPU_OBJ)

$(IDT_OBJ): $(IDT_SRC) kernel/arch/x86_64/idt.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(IDT_SRC) -o $(IDT_OBJ)

$(VMM_OBJ): $(VMM_SRC) kernel/arch/x86_64/vmm.hpp kernel/arch/x86_64/cpu.hpp kernel/pmm.hpp $(LIMINE_HEADER) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(VMM_SRC) -o $(VMM_OBJ)

$(HEAP_OBJ): $(HEAP_SRC) kernel/mm/heap.hpp kernel/arch/x86_64/vmm.hpp kernel/pmm.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(HEAP_SRC) -o $(HEAP_OBJ)

$(TIMER_OBJ): $(TIMER_SRC) kernel/arch/x86_64/timer.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(TIMER_SRC) -o $(TIMER_OBJ)

$(ACPI_OBJ): $(ACPI_SRC) kernel/arch/x86_64/acpi.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(ACPI_SRC) -o $(ACPI_OBJ)

$(APIC_OBJ): $(APIC_SRC) kernel/arch/x86_64/apic.hpp kernel/arch/x86_64/acpi.hpp kernel/arch/x86_64/vmm.hpp kernel/arch/x86_64/cpu.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(APIC_SRC) -o $(APIC_OBJ)

	$(CXX) $(CXXFLAGS) -c $(APIC_SRC) -o $(APIC_OBJ)

$(ASM_OBJ): $(ASM_SRC) | $(BUILD)
	$(NASM) -f elf64 $(ASM_SRC) -o $(ASM_OBJ)

$(RUST_OBJ): $(RUST_SRC) | $(BUILD)
	$(RUSTC) $(RUSTFLAGS) \
		--crate-type lib \
		--emit=obj \
		$(RUST_SRC) \
		-o $(RUST_OBJ)

$(KERNEL): $(CPP_OBJ) $(CPU_OBJ) $(IDT_OBJ) $(VMM_OBJ) $(HEAP_OBJ) $(TIMER_OBJ) $(ACPI_OBJ) $(APIC_OBJ) $(ASM_OBJ) $(RUST_OBJ)
	$(CXX) $(LDFLAGS) \
		$(CPP_OBJ) \
		$(CPU_OBJ) \
		$(IDT_OBJ) \
		$(VMM_OBJ) \
		$(HEAP_OBJ) \
		$(TIMER_OBJ) \
		$(ACPI_OBJ) \
		$(APIC_OBJ) \
		$(ASM_OBJ) \
		$(RUST_OBJ) \
		-lgcc \
		-o $(KERNEL)

check: $(KERNEL)
	@test -f boot/limine.conf || \
		(echo "ERROR: boot/limine.conf missing"; exit 1)
	@test -f $(LIMINE_DIR)/limine-bios.sys || \
		(echo "ERROR: limine-bios.sys missing"; exit 1)
	@test -f $(LIMINE_DIR)/limine-bios-cd.bin || \
		(echo "ERROR: limine-bios-cd.bin missing"; exit 1)
	@test -f $(LIMINE_DIR)/limine-uefi-cd.bin || \
		(echo "ERROR: limine-uefi-cd.bin missing"; exit 1)
	@test -x $(LIMINE) || \
		(echo "ERROR: Limine executable missing"; exit 1)

iso: $(ISO)

# Verify the built kernel and the BIOS/UEFI El Torito boot catalog.
verify: $(ISO)
	@readelf -h $(KERNEL) | grep -Eq 'Class:[[:space:]]+ELF64'
	@readelf -h $(KERNEL) | grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64'
	@$(XORRISO) -indev $(ISO) -report_el_torito as_mkisofs >/dev/null
	@test -s $(ISO)
	@echo "UniverseOS verification passed (ELF64 x86-64 kernel and bootable ISO image)."

$(ISO): $(KERNEL) boot/limine.conf
	@test -f $(LIMINE_DIR)/limine-bios.sys
	@test -f $(LIMINE_DIR)/limine-bios-cd.bin
	@test -f $(LIMINE_DIR)/limine-uefi-cd.bin
	@test -x $(LIMINE)

	mkdir -p $(ISO_ROOT)/boot/limine

	cp $(KERNEL) $(ISO_ROOT)/boot/kernel.elf
	cp boot/limine.conf $(ISO_ROOT)/boot/limine/limine.conf
	mkdir -p $(ISO_ROOT)/boot/wallpapers
	cp boot/wallpapers/*.ppm $(ISO_ROOT)/boot/wallpapers/

	cp $(LIMINE_DIR)/limine-bios.sys \
		$(ISO_ROOT)/boot/limine/

	cp $(LIMINE_DIR)/limine-bios-cd.bin \
		$(ISO_ROOT)/boot/limine/

	cp $(LIMINE_DIR)/limine-uefi-cd.bin \
		$(ISO_ROOT)/boot/limine/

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
	@echo "===================================="
	@echo "       UNIVERSEOS BUILD COMPLETE"
	@echo "===================================="
	@echo "ISO: $(ISO)"

pci-test: | $(BUILD)\n\t$(CXX) -std=c++20 -O2 -Wall -Wextra -Werror tools/pci_test.cpp -o $(BUILD)/pci_test\n\t$(BUILD)/pci_test\n\nstorage-test: | $(BUILD)
	$(CXX) -std=c++20 -O2 -Wall -Wextra -Werror tools/storage_block_test.cpp -o $(BUILD)/storage_block_test
	$(BUILD)/storage_block_test

clean:
	rm -rf $(BUILD)
