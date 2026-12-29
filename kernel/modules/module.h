#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_MODULE_EXPECTED_COUNT 100U

typedef enum UniverseModuleState {
    UNIVERSE_MODULE_PLANNED = 0,
    UNIVERSE_MODULE_EXPERIMENTAL = 1,
    UNIVERSE_MODULE_ACTIVE = 2
} UniverseModuleState;

typedef struct UniverseModuleDescriptor {
    const char *id;
    const char *name;
    const char *group;
    const char *description;
    const char *module_path;
    const char *implementation_path;
    UniverseModuleState state;
} UniverseModuleDescriptor;

/* Returns a stable, read-only pointer to all compile-time module descriptors. */
const UniverseModuleDescriptor *const *
universe_module_catalog(size_t *count);

#ifdef __cplusplus
}
#endif
