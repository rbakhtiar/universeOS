# Drivers

## Current support
The prototype includes framebuffer initialization using channel masks supplied by Limine, plus basic PS/2 keyboard and mouse polling. Mouse initialization checks device acknowledgements and retries explicit resend requests.

## APIC stage
The current APIC stage discovers MADT topology and maps local APIC and I/O APIC MMIO windows with cache controls. It enables the local APIC spurious vector and masks every I/O APIC input. Legacy PIC/PIT remains the active IRQ/timer path; APIC routing and APIC timer delivery are not enabled.

## Not yet claimed
The project does not claim complete USB, SATA/NVMe, audio, Wi-Fi, Ethernet, GPU acceleration, battery, or laptop-specific peripheral drivers.

## Driver proposals
Document device identifiers, bus/controller requirements, register and DMA needs, interrupt behaviour, initialization/failure handling, and a reproducible test plan. Do not claim hardware support without testing the stated device.
