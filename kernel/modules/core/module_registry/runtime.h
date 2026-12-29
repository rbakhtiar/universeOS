#pragma once

#include <stddef.h>
#include "../../module.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum UniverseModuleRuntimeState {
    UNIVERSE_MODULE_RUNTIME_UNBOUND = 0,
    UNIVERSE_MODULE_RUNTIME_BOUND = 1,
    UNIVERSE_MODULE_RUNTIME_STARTING = 2,
    UNIVERSE_MODULE_RUNTIME_READY = 3,
    UNIVERSE_MODULE_RUNTIME_FAILED = 4,
    UNIVERSE_MODULE_RUNTIME_STOPPED = 5
} UniverseModuleRuntimeState;

typedef enum UniverseModuleRuntimeError {
    UNIVERSE_MODULE_RUNTIME_ERROR_NONE = 0,
    UNIVERSE_MODULE_RUNTIME_ERROR_UNBOUND = 1,
    UNIVERSE_MODULE_RUNTIME_ERROR_DEPENDENCY = 2,
    UNIVERSE_MODULE_RUNTIME_ERROR_CYCLE = 3,
    UNIVERSE_MODULE_RUNTIME_ERROR_INITIALIZE = 4,
    UNIVERSE_MODULE_RUNTIME_ERROR_SELF_TEST = 5,
    UNIVERSE_MODULE_RUNTIME_ERROR_INVALID = 6
} UniverseModuleRuntimeError;

typedef int (*UniverseModuleInitialize)(void *context);
typedef int (*UniverseModuleSelfTest)(void *context);
typedef void (*UniverseModuleShutdown)(void *context);

typedef struct UniverseModuleOps {
    UniverseModuleInitialize initialize;
    UniverseModuleSelfTest self_test;
    UniverseModuleShutdown shutdown;
    void *context;
    const char *const *dependencies;
    size_t dependency_count;
} UniverseModuleOps;

typedef struct UniverseModuleRuntimeInfo {
    const UniverseModuleDescriptor *descriptor;
    UniverseModuleRuntimeState state;
    UniverseModuleRuntimeError last_error;
} UniverseModuleRuntimeInfo;

int universe_module_runtime_init(void);
int universe_module_runtime_register(const char *module_id,
                                     const UniverseModuleOps *operations);
int universe_module_runtime_start(const char *module_id);
int universe_module_runtime_start_all(void);
int universe_module_runtime_stop(const char *module_id);
int universe_module_runtime_get_info(const char *module_id,
                                     UniverseModuleRuntimeInfo *info_out);
size_t universe_module_runtime_count(UniverseModuleRuntimeState state);
size_t universe_module_runtime_bound_count(void);

/* Runtime operation sets are implemented beside their owning module folders. */
extern const UniverseModuleOps universe_module_ops_core_boot;
extern const UniverseModuleOps universe_module_ops_core_module_registry;
extern const UniverseModuleOps universe_module_ops_core_interrupts;
extern const UniverseModuleOps universe_module_ops_core_clock;
extern const UniverseModuleOps universe_module_ops_core_scheduler;
extern const UniverseModuleOps universe_module_ops_memory_physical;
extern const UniverseModuleOps universe_module_ops_memory_virtual;
extern const UniverseModuleOps universe_module_ops_memory_heap;
extern const UniverseModuleOps universe_module_ops_storage_ramfs;
extern const UniverseModuleOps universe_module_ops_storage_block;
extern const UniverseModuleOps universe_module_ops_drivers_ps2;

#ifdef __cplusplus
}
#endif
