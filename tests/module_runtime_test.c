#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include "runtime.h"

typedef struct TestModule {
    int init_result;
    int init_calls;
    int self_test_calls;
    int shutdown_calls;
    int order_number;
} TestModule;

static int order[8];
static size_t order_count = 0;

static int test_init(void *context) {
    TestModule *module = (TestModule *)context;
    ++module->init_calls;
    order[order_count++] = module->order_number;
    return module->init_result;
}

static int test_self_test(void *context) {
    TestModule *module = (TestModule *)context;
    ++module->self_test_calls;
    return 1;
}

static void test_shutdown(void *context) {
    ++((TestModule *)context)->shutdown_calls;
}

static int test_self_test_fail(void *context) {
    ++((TestModule *)context)->self_test_calls;
    return 0;
}

static const char *const physical_dependencies[] = {"core.boot"};
static const char *const virtual_dependencies[] = {"memory.physical"};

static void reset_order(void) {
    order_count = 0;
    for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i)
        order[i] = 0;
}

static void test_dependency_order_and_shutdown(void) {
    TestModule boot = {1, 0, 0, 0, 1};
    TestModule physical = {1, 0, 0, 0, 2};
    TestModule virtual_memory = {1, 0, 0, 0, 3};

    const UniverseModuleOps boot_ops = {
        test_init, test_self_test, test_shutdown, &boot, 0, 0
    };
    const UniverseModuleOps physical_ops = {
        test_init, test_self_test, test_shutdown, &physical,
        physical_dependencies, 1
    };
    const UniverseModuleOps virtual_ops = {
        test_init, test_self_test, test_shutdown, &virtual_memory,
        virtual_dependencies, 1
    };

    reset_order();
    assert(universe_module_runtime_init());
    assert(universe_module_runtime_register("core.boot", &boot_ops));
    assert(universe_module_runtime_register("memory.physical", &physical_ops));
    assert(universe_module_runtime_register("memory.virtual", &virtual_ops));

    assert(!universe_module_runtime_register("core.syscalls", &boot_ops));
    assert(!universe_module_runtime_register("core.boot", &boot_ops));
    assert(universe_module_runtime_bound_count() == 3);

    assert(universe_module_runtime_start("memory.virtual"));
    assert(order_count == 3);
    assert(order[0] == 1 && order[1] == 2 && order[2] == 3);
    assert(boot.self_test_calls == 1);
    assert(physical.self_test_calls == 1);
    assert(virtual_memory.self_test_calls == 1);
    assert(universe_module_runtime_count(UNIVERSE_MODULE_RUNTIME_READY) == 3);

    assert(!universe_module_runtime_stop("core.boot"));
    assert(universe_module_runtime_stop("memory.virtual"));
    assert(universe_module_runtime_stop("memory.physical"));
    assert(universe_module_runtime_stop("core.boot"));
    assert(virtual_memory.shutdown_calls == 1);
    assert(physical.shutdown_calls == 1);
    assert(boot.shutdown_calls == 1);
}

static void test_failed_initialization_and_self_test(void) {
    TestModule failure = {0, 0, 0, 0, 1};
    const UniverseModuleOps operations = {
        test_init, test_self_test, test_shutdown, &failure, 0, 0
    };

    assert(universe_module_runtime_init());
    assert(universe_module_runtime_register("core.cpu", &operations));
    assert(!universe_module_runtime_start("core.cpu"));

    UniverseModuleRuntimeInfo info = {};
    assert(universe_module_runtime_get_info("core.cpu", &info));
    assert(info.state == UNIVERSE_MODULE_RUNTIME_FAILED);
    assert(info.last_error == UNIVERSE_MODULE_RUNTIME_ERROR_INITIALIZE);
    assert(failure.self_test_calls == 0);

    TestModule self_test_failure = {1, 0, 0, 0, 2};
    const UniverseModuleOps bad_test_ops = {
        test_init, test_self_test_fail, test_shutdown, &self_test_failure, 0, 0
    };
    assert(universe_module_runtime_init());
    assert(universe_module_runtime_register("core.cpu", &bad_test_ops));
    assert(!universe_module_runtime_start("core.cpu"));
    assert(universe_module_runtime_get_info("core.cpu", &info));
    assert(info.last_error == UNIVERSE_MODULE_RUNTIME_ERROR_SELF_TEST);
    assert(self_test_failure.self_test_calls == 1);
    assert(self_test_failure.shutdown_calls == 1);
}

static void test_dependency_cycles(void) {
    TestModule first = {1, 0, 0, 0, 1};
    TestModule second = {1, 0, 0, 0, 2};
    static const char *const first_dep[] = {"memory.physical"};
    static const char *const second_dep[] = {"core.boot"};

    const UniverseModuleOps first_ops = {
        test_init, test_self_test, 0, &first, first_dep, 1
    };
    const UniverseModuleOps second_ops = {
        test_init, test_self_test, 0, &second, second_dep, 1
    };

    assert(universe_module_runtime_init());
    assert(universe_module_runtime_register("core.boot", &first_ops));
    assert(universe_module_runtime_register("memory.physical", &second_ops));
    assert(!universe_module_runtime_start("core.boot"));
    assert(universe_module_runtime_count(UNIVERSE_MODULE_RUNTIME_FAILED) == 2);
    assert(first.init_calls == 0 && second.init_calls == 0);
}

int main(void) {
    test_dependency_order_and_shutdown();
    test_failed_initialization_and_self_test();
    test_dependency_cycles();

    puts("UniverseOS module runtime tests: PASS");
    return 0;
}
