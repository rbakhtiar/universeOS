#include "runtime.h"
#include "vfs.h"

static int ramfs_initialize(void *context) {
    (void)context;
    uint64_t size = 0;
    return universe_vfs_get_size("/etc/boot.txt", &size);
}

static int ramfs_self_test(void *context) {
    (void)context;
    unsigned char sample[8];
    return universe_vfs_read("/etc/boot.txt", 0, sample,
                             sizeof(sample)) > 0;
}

static const char *const dependencies[] = {"memory.physical"};

const UniverseModuleOps universe_module_ops_storage_ramfs = {
    .initialize = ramfs_initialize,
    .self_test = ramfs_self_test,
    .dependencies = dependencies,
    .dependency_count = 1
};
