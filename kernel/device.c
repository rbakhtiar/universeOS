#include <stdint.h>
#include <stddef.h>
#include "device.h"

typedef struct UniverseDevice {
    UniverseDeviceInfo info;
    void *context;
    UniverseDeviceRead read_operation;
    UniverseDeviceWrite write_operation;
    UniverseDeviceControl control_operation;
    uint8_t active;
} UniverseDevice;

static UniverseDevice devices[UNIVERSE_DEVICE_MAX];
static uint32_t device_count = 0;
static int registry_ready = 0;

static size_t bounded_length(const char *value, size_t limit) {
    if (!value) return 0;
    size_t length = 0;
    while (length < limit && value[length]) ++length;
    return length;
}

static int names_equal(const char *left, const char *right) {
    if (!left || !right) return 0;
    size_t i = 0;
    while (left[i] && right[i] && left[i] == right[i]) ++i;
    return left[i] == '\0' && right[i] == '\0';
}

static int valid_state(UniverseDeviceState state) {
    return state >= UNIVERSE_DEVICE_OFFLINE && state <= UNIVERSE_DEVICE_FAILED;
}

static int find_device(const char *name) {
    if (!registry_ready || !name) return -1;
    for (uint32_t i = 0; i < device_count; ++i)
        if (devices[i].active && names_equal(devices[i].info.name, name))
            return (int)i;
    return -1;
}

void universe_device_registry_init(void) {
    /* devices[] is zero-initialized kernel .bss. */
    device_count = 0;
    registry_ready = 1;
}

int universe_device_register(const char *name, UniverseDeviceKind kind,
    UniverseDeviceState state, void *context, UniverseDeviceRead read_operation,
    UniverseDeviceWrite write_operation, UniverseDeviceControl control_operation) {
    if (!registry_ready || !name || kind <= UNIVERSE_DEVICE_UNKNOWN ||
        kind > UNIVERSE_DEVICE_NETWORK || !valid_state(state))
        return 0;

    const size_t length = bounded_length(name, UNIVERSE_DEVICE_NAME_MAX + 1U);
    if (length == 0 || length > UNIVERSE_DEVICE_NAME_MAX ||
        find_device(name) >= 0 || device_count >= UNIVERSE_DEVICE_MAX)
        return 0;

    UniverseDevice *device = &devices[device_count];
    for (size_t i = 0; i <= length; ++i) device->info.name[i] = name[i];
    device->info.kind = (uint32_t)kind;
    device->info.state = (uint32_t)state;
    device->context = context;
    device->read_operation = read_operation;
    device->write_operation = write_operation;
    device->control_operation = control_operation;
    device->active = 1;
    ++device_count;
    return 1;
}

int universe_device_set_state(const char *name, UniverseDeviceState state) {
    if (!valid_state(state)) return 0;
    const int index = find_device(name);
    if (index < 0) return 0;
    devices[index].info.state = (uint32_t)state;
    return 1;
}

int universe_device_get_info(const char *name, UniverseDeviceInfo *info_out) {
    if (!info_out) return 0;
    const int index = find_device(name);
    if (index < 0) return 0;
    *info_out = devices[index].info;
    return 1;
}

uint32_t universe_device_count(void) {
    return registry_ready ? device_count : 0;
}

static UniverseDevice *get_operational_device(const char *name) {
    const int index = find_device(name);
    if (index < 0) return 0;
    UniverseDevice *device = &devices[index];
    if (device->info.state != UNIVERSE_DEVICE_ONLINE &&
        device->info.state != UNIVERSE_DEVICE_DEGRADED)
        return 0;
    return device;
}

int universe_device_read(const char *name, void *buffer, size_t size) {
    UniverseDevice *device = get_operational_device(name);
    if (!device || !device->read_operation || (!buffer && size)) return 0;
    return device->read_operation(device->context, buffer, size);
}
int universe_device_write(const char *name, const void *buffer, size_t size) {
    UniverseDevice *device = get_operational_device(name);
    if (!device || !device->write_operation || (!buffer && size)) return 0;
    return device->write_operation(device->context, buffer, size);
}
int universe_device_control(const char *name, uint32_t command, uintptr_t argument) {
    UniverseDevice *device = get_operational_device(name);
    if (!device || !device->control_operation) return 0;
    return device->control_operation(device->context, command, argument);
}
