#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "device.h"

typedef struct TestContext { uint8_t value; uint32_t writes; uint32_t controls; } TestContext;
static int read_test(void *ctx, void *buffer, size_t size) {
    if (!ctx || !buffer || size < 1) return 0;
    ((uint8_t *)buffer)[0] = ((TestContext *)ctx)->value;
    return 1;
}
static int write_test(void *ctx, const void *buffer, size_t size) {
    if (!ctx || !buffer || size < 1) return 0;
    TestContext *state = (TestContext *)ctx;
    state->value = ((const uint8_t *)buffer)[0];
    ++state->writes;
    return 1;
}
static int control_test(void *ctx, uint32_t command, uintptr_t argument) {
    if (!ctx || command != 7 || argument != 42) return 0;
    ++((TestContext *)ctx)->controls;
    return 1;
}
int main(void) {
    TestContext state = {0};
    universe_device_registry_init();
    assert(universe_device_count() == 0);
    assert(universe_device_register("serial0", UNIVERSE_DEVICE_CONSOLE,
        UNIVERSE_DEVICE_ONLINE, &state, read_test, write_test, control_test));
    assert(universe_device_count() == 1);
    assert(!universe_device_register("serial0", UNIVERSE_DEVICE_CONSOLE,
        UNIVERSE_DEVICE_ONLINE, &state, read_test, write_test, control_test));
    assert(!universe_device_register("", UNIVERSE_DEVICE_CONSOLE,
        UNIVERSE_DEVICE_ONLINE, &state, read_test, write_test, control_test));
    assert(!universe_device_register("this-device-name-is-too-long",
        UNIVERSE_DEVICE_INPUT, UNIVERSE_DEVICE_ONLINE, &state, read_test, 0, 0));
    uint8_t out = 0xA5, in = 0;
    assert(universe_device_write("serial0", &out, 1));
    assert(state.value == 0xA5 && state.writes == 1);
    assert(universe_device_read("serial0", &in, 1) && in == 0xA5);
    assert(universe_device_control("serial0", 7, 42) && state.controls == 1);
    UniverseDeviceInfo info = {};
    assert(universe_device_get_info("serial0", &info));
    assert(info.kind == UNIVERSE_DEVICE_CONSOLE);
    assert(info.state == UNIVERSE_DEVICE_ONLINE);
    assert(universe_device_set_state("serial0", UNIVERSE_DEVICE_OFFLINE));
    assert(!universe_device_read("serial0", &in, 1));
    assert(!universe_device_write("serial0", &out, 1));
    assert(!universe_device_control("serial0", 7, 42));
    assert(universe_device_set_state("serial0", UNIVERSE_DEVICE_DEGRADED));
    assert(universe_device_read("serial0", &in, 1));
    assert(!universe_device_set_state("missing", UNIVERSE_DEVICE_FAILED));
    universe_device_registry_init();
    assert(universe_device_count() == 0);
    assert(!universe_device_get_info("serial0", &info));
    puts("UniverseOS device registry tests: PASS");
    return 0;
}
