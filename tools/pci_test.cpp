#include "../kernel/pci.hpp"
#include <stdio.h>

int main() {
    int failures = 0;
    const PCI::Device modern{0, 4, 0, 0x1AF4, 0x1042, 0x01, 0x00, 0x00, 0};
    const PCI::Device legacy{0, 5, 0, 0x1AF4, 0x1001, 0x01, 0x00, 0x00, 0};
    const PCI::Device network{0, 6, 0, 0x1AF4, 0x1041, 0x02, 0x00, 0x00, 0};
    const PCI::Device other{0, 7, 0, 0x1234, 0x1042, 0x01, 0x00, 0x00, 0};

    if (!PCI::present(0x12348086U)) ++failures;
    if (PCI::present(0xFFFFFFFFU)) ++failures;
    if (!PCI::is_virtio_block(modern)) ++failures;
    if (!PCI::is_virtio_block(legacy)) ++failures;
    if (PCI::is_virtio_block(network)) ++failures;
    if (PCI::is_virtio_block(other)) ++failures;

    if (failures) {
        printf("PCI discovery tests failed: %d\n", failures);
        return 1;
    }
    printf("PCI discovery classification tests passed.\n");
    return 0;
}
