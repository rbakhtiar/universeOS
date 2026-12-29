#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define UNIVERSE_DEVICE_NAME_MAX 23U
#define UNIVERSE_DEVICE_MAX 32U
typedef enum UniverseDeviceKind {
    UNIVERSE_DEVICE_UNKNOWN = 0,
    UNIVERSE_DEVICE_CONSOLE = 1,
    UNIVERSE_DEVICE_DISPLAY = 2,
    UNIVERSE_DEVICE_INPUT = 3,
    UNIVERSE_DEVICE_TIMER = 4,
    UNIVERSE_DEVICE_STORAGE = 5,
    UNIVERSE_DEVICE_NETWORK = 6
} UniverseDeviceKind;
typedef enum UniverseDeviceState {
    UNIVERSE_DEVICE_OFFLINE = 0,
    UNIVERSE_DEVICE_ONLINE = 1,
    UNIVERSE_DEVICE_DEGRADED = 2,
    UNIVERSE_DEVICE_FAILED = 3
} UniverseDeviceState;
typedef int (*UniverseDeviceRead)(void *context, void *buffer, size_t size);
typedef int (*UniverseDeviceWrite)(void *context, const void *buffer, size_t size);
typedef int (*UniverseDeviceControl)(void *context, uint32_t command, uintptr_t argument);
typedef struct UniverseDeviceInfo {
    char name[UNIVERSE_DEVICE_NAME_MAX + 1U];
    uint32_t kind;
    uint32_t state;
} UniverseDeviceInfo;
void universe_device_registry_init(void);
int universe_device_register(const char *name, UniverseDeviceKind kind,
    UniverseDeviceState state, void *context, UniverseDeviceRead read_operation,
    UniverseDeviceWrite write_operation, UniverseDeviceControl control_operation);
int universe_device_set_state(const char *name, UniverseDeviceState state);
int universe_device_get_info(const char *name, UniverseDeviceInfo *info_out);
uint32_t universe_device_count(void);
int universe_device_read(const char *name, void *buffer, size_t size);
int universe_device_write(const char *name, const void *buffer, size_t size);
int universe_device_control(const char *name, uint32_t command, uintptr_t argument);
#ifdef __cplusplus
}
#endif
