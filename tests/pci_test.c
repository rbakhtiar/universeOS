#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "pci.h"
typedef struct MockPciDevice {
    uint8_t bus, device, function;
    uint32_t identity, class_register, header_register;
    uint32_t bars[6], interrupt_register;
} MockPciDevice;
typedef struct MockPciBus { MockPciDevice devices[3]; uint32_t count, reads; } MockPciBus;
static uint32_t mock_read(uint8_t bus, uint8_t device, uint8_t function,
                          uint8_t offset, void *context) {
    MockPciBus *mock = (MockPciBus *)context;
    ++mock->reads;
    for (uint32_t i = 0; i < mock->count; ++i) {
        MockPciDevice *d = &mock->devices[i];
        if (d->bus != bus || d->device != device || d->function != function) continue;
        if (offset == 0x00) return d->identity;
        if (offset == 0x08) return d->class_register;
        if (offset == 0x0C) return d->header_register;
        if (offset >= 0x10 && offset <= 0x24) return d->bars[(offset - 0x10) / 4];
        if (offset == 0x3C) return d->interrupt_register;
        return 0;
    }
    return UINT32_MAX;
}
static void setup_mock(MockPciBus *mock) {
    mock->count = 3; mock->reads = 0;
    mock->devices[0] = (MockPciDevice){
        .bus=0,.device=1,.function=0,.identity=0x56781234U,
        .class_register=0x02000001U,.header_register=0x00800000U,
        .bars={0xD0000000U,0x0000C001U,0xD000000CU,0x00000001U,0,0},
        .interrupt_register=0x0000010BU
    };
    mock->devices[1] = (MockPciDevice){
        .bus=0,.device=1,.function=1,.identity=0x0102ABCDU,
        .class_register=0x06040002U,.header_register=0,
        .bars={0xD0010000U,0,0,0,0,0},.interrupt_register=0x0000020AU
    };
    mock->devices[2] = (MockPciDevice){
        .bus=0,.device=2,.function=0,.identity=0x100E8086U,
        .class_register=0x03000003U,.header_register=0,
        .bars={0xE0000000U,0,0,0,0,0},.interrupt_register=0x00000105U
    };
    universe_pci_test_set_config_reader(mock_read, mock);
}
int main(void) {
    MockPciBus mock = {0}; setup_mock(&mock);
    assert(universe_pci_scan() == 3);
    assert(universe_pci_count() == 3);
    assert(mock.reads > 8000);
    UniversePciDevice device = {0};
    assert(universe_pci_get(0, &device));
    assert(device.bus==0 && device.device==1 && device.function==0);
    assert(device.vendor_id==0x1234 && device.device_id==0x5678);
    assert(device.class_code==0x02 && device.subclass==0x00);
    assert(device.revision==1 && device.header_type==0x80);
    assert(device.bars[0]==0xD0000000U && device.bars[1]==0x0000C001U);
    assert(device.interrupt_line==11 && device.interrupt_pin==1);

    UniversePciBar bar = {0};
    assert(universe_pci_get_bar(0, 0, &bar));
    assert(bar.base_address == 0xD0000000ULL);
    assert(bar.is_io == 0 && bar.is_64bit == 0 && bar.prefetchable == 0);

    assert(universe_pci_get_bar(0, 1, &bar));
    assert(bar.base_address == 0x0000C000ULL);
    assert(bar.is_io == 1 && bar.is_64bit == 0);

    assert(universe_pci_get_bar(0, 2, &bar));
    assert(bar.base_address == 0x00000001D0000000ULL);
    assert(bar.is_io == 0 && bar.is_64bit == 1 && bar.prefetchable == 1);
    assert(!universe_pci_get_bar(0, 3, &bar)); /* Upper half of the 64-bit BAR. */
    assert(!universe_pci_get_bar(0, 6, &bar));
    assert(!universe_pci_get_bar(3, 0, &bar));
    assert(!universe_pci_get_bar(0, 0, 0));

    UniversePciBar bar = {0};
    assert(universe_pci_get_bar(0, 0, &bar));
    assert(bar.base_address == 0xD0000000ULL);
    assert(bar.is_io == 0 && bar.is_64bit == 0 && bar.prefetchable == 0);

    assert(universe_pci_get_bar(0, 1, &bar));
    assert(bar.base_address == 0x0000C000ULL);
    assert(bar.is_io == 1 && bar.is_64bit == 0);

    assert(universe_pci_get_bar(0, 2, &bar));
    assert(bar.base_address == 0x00000001D0000000ULL);
    assert(bar.is_io == 0 && bar.is_64bit == 1 && bar.prefetchable == 1);
    assert(!universe_pci_get_bar(0, 3, &bar)); /* Upper half of the 64-bit BAR. */
    assert(!universe_pci_get_bar(0, 6, &bar));
    assert(!universe_pci_get_bar(3, 0, &bar));
    assert(!universe_pci_get_bar(0, 0, 0));
    assert(universe_pci_get(1, &device));
    assert(device.device==1 && device.function==1);
    assert(device.vendor_id==0xABCD && device.device_id==0x0102);
    assert(device.class_code==0x06 && device.subclass==0x04);
    assert(universe_pci_get(2, &device));
    assert(device.device==2 && device.function==0);
    assert(device.vendor_id==0x8086 && device.device_id==0x100E);
    assert(device.class_code==0x03 && device.bars[0]==0xE0000000U);
    assert(!universe_pci_get(3, &device));
    assert(!universe_pci_get(0, 0));
    assert(universe_pci_scan()==3 && universe_pci_count()==3);
    universe_pci_test_set_config_reader(0, 0);
    assert(universe_pci_scan()==0 && universe_pci_count()==0);
    puts("UniverseOS PCI enumeration tests: PASS");
    return 0;
}
