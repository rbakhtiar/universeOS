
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
ASM_SRC  := kernel/arch.asm
RUST_SRC := kernel/rust_core.rs
MEMORY_SRC := kernel/memory.c
HEAP_SRC := kernel/heap.c
VMM_SRC := kernel/vmm.c
TASK_SRC := kernel/task.c
PROCESS_SRC := kernel/process.c
VFS_SRC := kernel/vfs.c
PS2_SRC := kernel/drivers/ps2.c
DEVICE_SRC := kernel/device.c
PCI_SRC := kernel/pci.c
BLOCK_SRC := kernel/block.c
ATA_SRC := kernel/ata_pio.c
INTERRUPTS_SRC := kernel/interrupts.cpp
SERIAL_SRC := kernel/src/serial.cpp
MODULE_SRC := $(sort $(wildcard kernel/modules/*/*/module.c))
MODULE_OBJ := $(patsubst kernel/modules/%.c,$(BUILD)/modules/%.o,$(MODULE_SRC))
MODULE_CODE_SRC := $(sort $(wildcard kernel/modules/*/*/runtime.c) kernel/modules/core/module_registry/runtime_manager.c)
MODULE_CODE_OBJ := $(patsubst kernel/modules/%.c,$(BUILD)/modules/%.o,$(MODULE_CODE_SRC))
MODULE_CATALOG_OBJ := $(BUILD)/modules/catalog.o

CPP_OBJ  := $(BUILD)/kernel.o
ASM_OBJ  := $(BUILD)/arch.o
RUST_OBJ := $(BUILD)/rust_core.o
MEMORY_OBJ := $(BUILD)/memory.o
HEAP_OBJ := $(BUILD)/heap.o
VMM_OBJ := $(BUILD)/vmm.o
TASK_OBJ := $(BUILD)/task.o
PROCESS_OBJ := $(BUILD)/process.o
VFS_OBJ := $(BUILD)/vfs.o
PS2_OBJ := $(BUILD)/ps2.o
DEVICE_OBJ := $(BUILD)/device.o
PCI_OBJ := $(BUILD)/pci.o
BLOCK_OBJ := $(BUILD)/block.o
ATA_OBJ := $(BUILD)/ata_pio.o
GPT_SRC := kernel/gpt.c
GPT_OBJ := $(BUILD)/gpt.o
RAMDISK_SRC := kernel/ramdisk.c
RAMDISK_OBJ := $(BUILD)/ramdisk.o
FAT32_SRC := kernel/fat32.c
FAT32_OBJ := $(BUILD)/fat32.o
INTERRUPTS_OBJ := $(BUILD)/interrupts.o
SERIAL_OBJ := $(BUILD)/serial.o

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
	-mno-mmx \
	-mno-sse \
	-mno-sse2 \
	-mno-avx \
	-mcmodel=kernel \
	-mno-red-zone \
	-I$(INCLUDE) \
	-Ikernel \
	-Ikernel/include

CFLAGS := \
	-std=c11 \
	-O2 \
	-Wall \
	-Wextra \
	-Werror \
	-ffreestanding \
	-fno-builtin \
	-fno-stack-protector \
	-fno-pic \
	-fno-pie \
	-m64 \
	-mno-mmx \
	-mno-sse \
	-mno-sse2 \
	-mno-avx \
	-mcmodel=kernel \
	-mno-red-zone \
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

.PHONY: all clean iso check test test-memory test-heap test-vmm test-vfs test-device test-pci test-interrupts test-task test-process test-block test-ata test-gpt test-ramdisk test-fat32 test-module-catalog test-module-runtime

all: $(ISO)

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

$(CPP_OBJ): $(CPP_SRC) kernel/mouse.hpp kernel/memory.h kernel/heap.h kernel/vmm.h kernel/task.h kernel/process.h kernel/vfs.h kernel/drivers/ps2.h kernel/device.h kernel/modules/module.h kernel/modules/core/module_registry/runtime.h kernel/include/kernel/interrupts.hpp kernel/include/kernel/serial.hpp kernel/pci.h kernel/block.h $(LIMINE_HEADER) | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(CPP_SRC) -o $(CPP_OBJ)

$(MEMORY_OBJ): $(MEMORY_SRC) kernel/memory.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(MEMORY_SRC) -o $(MEMORY_OBJ)

$(HEAP_OBJ): $(HEAP_SRC) kernel/heap.h kernel/memory.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(HEAP_SRC) -o $(HEAP_OBJ)

$(VMM_OBJ): $(VMM_SRC) kernel/vmm.h kernel/memory.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(VMM_SRC) -o $(VMM_OBJ)

$(TASK_OBJ): $(TASK_SRC) kernel/task.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(TASK_SRC) -o $(TASK_OBJ)

$(PROCESS_OBJ): $(PROCESS_SRC) kernel/process.h kernel/vmm.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(PROCESS_SRC) -o $(PROCESS_OBJ)

$(VFS_OBJ): $(VFS_SRC) kernel/vfs.h kernel/memory.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(VFS_SRC) -o $(VFS_OBJ)

$(PS2_OBJ): $(PS2_SRC) kernel/drivers/ps2.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(PS2_SRC) -o $(PS2_OBJ)

$(DEVICE_OBJ): $(DEVICE_SRC) kernel/device.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(DEVICE_SRC) -o $(DEVICE_OBJ)

$(PCI_OBJ): $(PCI_SRC) kernel/pci.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(PCI_SRC) -o $(PCI_OBJ)

$(BLOCK_OBJ): $(BLOCK_SRC) kernel/block.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(BLOCK_SRC) -o $(BLOCK_OBJ)

$(ATA_OBJ): $(ATA_SRC) kernel/ata_pio.h kernel/block.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(ATA_SRC) -o $(ATA_OBJ)

$(GPT_OBJ): $(GPT_SRC) kernel/gpt.h kernel/block.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(GPT_SRC) -o $(GPT_OBJ)

$(RAMDISK_OBJ): $(RAMDISK_SRC) kernel/ramdisk.h kernel/block.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(RAMDISK_SRC) -o $(RAMDISK_OBJ)

$(FAT32_OBJ): $(FAT32_SRC) kernel/fat32.h kernel/block.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(FAT32_SRC) -o $(FAT32_OBJ)

$(INTERRUPTS_OBJ): $(INTERRUPTS_SRC) kernel/include/kernel/interrupts.hpp kernel/include/kernel/serial.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(INTERRUPTS_SRC) -o $(INTERRUPTS_OBJ)

$(SERIAL_OBJ): $(SERIAL_SRC) kernel/include/kernel/serial.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(SERIAL_SRC) -o $(SERIAL_OBJ)

$(MODULE_CATALOG_OBJ): kernel/modules/catalog.c kernel/modules/module.h | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Ikernel/modules -c $< -o $@

$(BUILD)/modules/%.o: kernel/modules/%.c | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Ikernel/modules -Ikernel/modules/core/module_registry -c $< -o $@

$(ASM_OBJ): $(ASM_SRC) | $(BUILD)
	$(NASM) -f elf64 $(ASM_SRC) -o $(ASM_OBJ)

$(RUST_OBJ): $(RUST_SRC) | $(BUILD)
	$(RUSTC) $(RUSTFLAGS) \
		--crate-type lib \
		--emit=obj \
		$(RUST_SRC) \
		-o $(RUST_OBJ)

$(KERNEL): $(CPP_OBJ) $(ASM_OBJ) $(RUST_OBJ) $(MODULE_CATALOG_OBJ) $(MODULE_OBJ) $(MODULE_CODE_OBJ) $(MEMORY_OBJ) $(HEAP_OBJ) $(VMM_OBJ) $(TASK_OBJ) $(PROCESS_OBJ) $(VFS_OBJ) $(PS2_OBJ) $(DEVICE_OBJ) $(PCI_OBJ) $(BLOCK_OBJ) $(ATA_OBJ) $(GPT_OBJ) $(RAMDISK_OBJ) $(FAT32_OBJ) $(INTERRUPTS_OBJ) $(SERIAL_OBJ)
	$(CXX) $(LDFLAGS) \
		$(CPP_OBJ) \
		$(ASM_OBJ) \
		$(RUST_OBJ) \
		$(MODULE_CATALOG_OBJ) \
		$(MODULE_OBJ) \
		$(MODULE_CODE_OBJ) \
		$(MEMORY_OBJ) \
		$(HEAP_OBJ) \
		$(VMM_OBJ) \
		$(TASK_OBJ) \
		$(PROCESS_OBJ) \
		$(VFS_OBJ) \
		$(PS2_OBJ) \
		$(DEVICE_OBJ) \
		$(PCI_OBJ) \
		$(BLOCK_OBJ) \
		$(ATA_OBJ) \
		$(GPT_OBJ) \
		$(RAMDISK_OBJ) \
		$(FAT32_OBJ) \
		$(INTERRUPTS_OBJ) \
		$(SERIAL_OBJ) \
		-lgcc \
		-o $(KERNEL)

test-memory: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel \
		kernel/memory.c tests/memory_test.c -o $(BUILD)/memory-tests
	$(BUILD)/memory-tests

test-heap: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel \
		kernel/memory.c kernel/heap.c tests/heap_test.c -o $(BUILD)/heap-tests
	$(BUILD)/heap-tests

test-vmm: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DUNIVERSE_VMM_TEST -Ikernel \
		kernel/memory.c kernel/vmm.c tests/vmm_test.c -o $(BUILD)/vmm-tests
	$(BUILD)/vmm-tests

test-vfs: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel \
		kernel/memory.c kernel/vfs.c tests/vfs_test.c -o $(BUILD)/vfs-tests
	$(BUILD)/vfs-tests

test-device: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel \
		kernel/device.c tests/device_test.c -o $(BUILD)/device-tests
	$(BUILD)/device-tests

test-pci: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DUNIVERSE_PCI_TEST -Ikernel \
		kernel/pci.c tests/pci_test.c -o $(BUILD)/pci-tests
	$(BUILD)/pci-tests

test-interrupts: | $(BUILD)
	$(CXX) -std=c++20 -O2 -Wall -Wextra -Werror -DUNIVERSE_INTERRUPT_TEST \
		-Ikernel -Ikernel/include kernel/interrupts.cpp tests/interrupts_test.cpp \
		-o $(BUILD)/interrupt-tests
	$(BUILD)/interrupt-tests

test-task: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DUNIVERSE_TASK_TEST -Ikernel \
		kernel/task.c tests/task_test.c -o $(BUILD)/task-tests
	$(BUILD)/task-tests

test-process: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DUNIVERSE_VMM_TEST -Ikernel \
		kernel/memory.c kernel/vmm.c kernel/process.c tests/process_test.c \
		-o $(BUILD)/process-tests
	$(BUILD)/process-tests

test-block: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DUNIVERSE_BLOCK_TEST -Ikernel \
		kernel/block.c tests/block_test.c -o $(BUILD)/block-tests
	$(BUILD)/block-tests

test-ata: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -DUNIVERSE_ATA_TEST -Ikernel \
		kernel/block.c kernel/ata_pio.c tests/ata_pio_test.c \
		-o $(BUILD)/ata-pio-tests
	$(BUILD)/ata-pio-tests

test-gpt: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel \
		kernel/block.c kernel/gpt.c tests/gpt_test.c -o $(BUILD)/gpt-tests
	$(BUILD)/gpt-tests

test-ramdisk: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel \
		kernel/block.c kernel/ramdisk.c tests/ramdisk_test.c -o $(BUILD)/ramdisk-tests
	$(BUILD)/ramdisk-tests

test-fat32: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel \
		kernel/block.c kernel/ramdisk.c kernel/fat32.c tests/fat32_test.c \
		-o $(BUILD)/fat32-tests
	$(BUILD)/fat32-tests

test-module-catalog: | $(BUILD)
	python3 scripts/verify-module-tree.py
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Ikernel/modules \
		kernel/modules/catalog.c $(MODULE_SRC) tests/module_catalog_test.c \
		-o $(BUILD)/module-catalog-tests
	$(BUILD)/module-catalog-tests

test-module-runtime: | $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror \
		-Ikernel/modules -Ikernel/modules/core/module_registry \
		kernel/modules/catalog.c $(MODULE_SRC) \
		kernel/modules/core/module_registry/runtime_manager.c \
		tests/module_runtime_test.c -o $(BUILD)/module-runtime-tests
	$(BUILD)/module-runtime-tests

test: test-memory test-heap test-vmm test-process test-vfs test-device test-pci test-interrupts test-task test-block test-ata test-gpt test-ramdisk test-fat32 test-module-catalog test-module-runtime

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

$(ISO): $(KERNEL) boot/limine.conf
	@test -f $(LIMINE_DIR)/limine-bios.sys
	@test -f $(LIMINE_DIR)/limine-bios-cd.bin
	@test -f $(LIMINE_DIR)/limine-uefi-cd.bin
	@test -x $(LIMINE)

	mkdir -p $(ISO_ROOT)/boot/limine

	cp $(KERNEL) $(ISO_ROOT)/boot/kernel.elf
	cp boot/limine.conf $(ISO_ROOT)/boot/limine/limine.conf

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

clean:
	rm -rf $(BUILD)
