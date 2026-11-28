CXX      = x86_64-elf-g++
NASM     = nasm
LD       = x86_64-elf-g++

BUILD    = build
KERNEL   = $(BUILD)/kernel.elf

CXXFLAGS = -std=c++20 \
           -ffreestanding \
           -fno-exceptions \
           -fno-rtti \
           -fno-stack-protector \
           -fno-pic \
           -mno-red-zone \
           -mcmodel=kernel \
           -mno-mmx \
           -mno-sse \
           -mno-sse2 \
           -Wall -Wextra \
           -O2

LDFLAGS  = -T kernel/linker.ld \
           -nostdlib \
           -static \
           -z max-page-size=0x1000

all: $(KERNEL)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/kernel.o: kernel/kernel.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/arch.o: kernel/arch.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(KERNEL): $(BUILD)/kernel.o $(BUILD)/arch.o
	$(LD) $(LDFLAGS) $^ -o $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
