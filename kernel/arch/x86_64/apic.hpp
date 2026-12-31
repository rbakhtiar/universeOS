#pragma once
#include "acpi.hpp"

namespace APIC {
// Maps and initializes the local APIC, discovers I/O APIC versions, and masks
// every I/O APIC input. PIC/PIT remains the active timer/IRQ fallback for now.
bool initialize(const ACPI::MadtInfo& madt);
bool is_initialized();
uint32_t io_apic_count();
}
