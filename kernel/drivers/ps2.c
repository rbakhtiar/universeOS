#include <stdint.h>
#include "drivers/ps2.h"

#define PS2_DATA_PORT 0x60
#define PS2_STATUS_PORT 0x64
#define PS2_COMMAND_PORT 0x64
#define PS2_WAIT_LIMIT 100000U

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}
static int wait_input_clear(void) {
    for (uint32_t i = 0; i < PS2_WAIT_LIMIT; ++i) {
        if (!(inb(PS2_STATUS_PORT) & 0x02)) return 1;
        __asm__ volatile("pause");
    }
    return 0;
}
static int wait_output_full(void) {
    for (uint32_t i = 0; i < PS2_WAIT_LIMIT; ++i) {
        if (inb(PS2_STATUS_PORT) & 0x01) return 1;
        __asm__ volatile("pause");
    }
    return 0;
}
static int controller_command(uint8_t command) {
    if (!wait_input_clear()) return 0;
    outb(PS2_COMMAND_PORT, command);
    return 1;
}
static int controller_data_write(uint8_t value) {
    if (!wait_input_clear()) return 0;
    outb(PS2_DATA_PORT, value);
    return 1;
}
static int controller_data_read(uint8_t *value) {
    if (!value || !wait_output_full()) return 0;
    *value = inb(PS2_DATA_PORT);
    return 1;
}
static int mouse_command(uint8_t command) {
    uint8_t response = 0;
    if (!controller_command(0xD4) ||
        !controller_data_write(command) ||
        !controller_data_read(&response))
        return 0;
    return response == 0xFA;
}
int universe_ps2_initialize_mouse(void) {
    if (!controller_command(0xA8)) return 0;
    if (!mouse_command(0xF5)) return 0;
    if (!mouse_command(0xF6)) return 0;
    if (!mouse_command(0xF4)) return 0;
    return 1;
}
int universe_ps2_poll(uint8_t *source_out, uint8_t *value_out) {
    if (!source_out || !value_out) return 0;
    const uint8_t status = inb(PS2_STATUS_PORT);
    if (!(status & 0x01)) return 0;
    *value_out = inb(PS2_DATA_PORT);
    *source_out = (status & 0x20) ? 1 : 0;
    return 1;
}

int universe_ps2_read_event(void *context, void *buffer, size_t size) {
    (void)context;
    if (!buffer || size < sizeof(UniversePs2Event))
        return 0;
    UniversePs2Event *event = (UniversePs2Event *)buffer;
    return universe_ps2_poll(&event->source, &event->value);
}
