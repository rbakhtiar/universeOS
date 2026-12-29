#include "module.h"

const UniverseModuleDescriptor universe_module_core_interrupts = {
    .id = "core.interrupts",
    .name = "Interrupt and exception core",
    .group = "Kernel Core",
    .description = "IDT gates, CPU exception dispatch, PIC remapping, and PIT timer IRQ.",
    .module_path = "kernel/modules/core/interrupts",
    .implementation_path = "kernel/interrupts.cpp; kernel/arch.asm",
    .state = UNIVERSE_MODULE_ACTIVE
};
