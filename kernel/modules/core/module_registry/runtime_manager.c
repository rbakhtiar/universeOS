#include <stddef.h>
#include "runtime.h"

#define RUNTIME_CAPACITY UNIVERSE_MODULE_EXPECTED_COUNT

typedef struct RuntimeEntry {
    const UniverseModuleDescriptor *descriptor;
    const UniverseModuleOps *operations;
    UniverseModuleRuntimeState state;
    UniverseModuleRuntimeError last_error;
} RuntimeEntry;

static RuntimeEntry entries[RUNTIME_CAPACITY];
static size_t entry_count = 0;
static int runtime_ready = 0;

static int text_equal(const char *left, const char *right) {
    if (!left || !right)
        return 0;

    size_t i = 0;
    while (left[i] && right[i] && left[i] == right[i])
        ++i;

    return left[i] == '\0' && right[i] == '\0';
}

static int valid_text(const char *value) {
    return value && value[0] != '\0';
}

static int find_entry(const char *module_id) {
    if (!runtime_ready || !valid_text(module_id))
        return -1;

    for (size_t i = 0; i < entry_count; ++i) {
        if (text_equal(entries[i].descriptor->id, module_id))
            return (int)i;
    }

    return -1;
}

int universe_module_runtime_init(void) {
    size_t count = 0;
    const UniverseModuleDescriptor *const *catalog =
        universe_module_catalog(&count);

    if (!catalog || count != UNIVERSE_MODULE_EXPECTED_COUNT)
        return 0;

    for (size_t i = 0; i < count; ++i) {
        if (!catalog[i] || !valid_text(catalog[i]->id) ||
            !valid_text(catalog[i]->name))
            return 0;

        for (size_t j = 0; j < i; ++j) {
            if (text_equal(catalog[i]->id, catalog[j]->id))
                return 0;
        }
    }

    for (size_t i = 0; i < RUNTIME_CAPACITY; ++i) {
        entries[i].descriptor = 0;
        entries[i].operations = 0;
        entries[i].state = UNIVERSE_MODULE_RUNTIME_UNBOUND;
        entries[i].last_error = UNIVERSE_MODULE_RUNTIME_ERROR_NONE;
    }

    for (size_t i = 0; i < count; ++i)
        entries[i].descriptor = catalog[i];

    entry_count = count;
    runtime_ready = 1;
    return 1;
}

int universe_module_runtime_register(const char *module_id,
                                     const UniverseModuleOps *operations) {
    const int index = find_entry(module_id);

    if (index < 0 || !operations || !operations->initialize ||
        (operations->dependency_count != 0 && !operations->dependencies))
        return 0;

    RuntimeEntry *entry = &entries[index];

    /* Planned entries are design records, not executable modules. */
    if (entry->descriptor->state == UNIVERSE_MODULE_PLANNED ||
        entry->operations)
        return 0;

    for (size_t i = 0; i < operations->dependency_count; ++i) {
        const char *dependency = operations->dependencies[i];

        if (!valid_text(dependency) || text_equal(dependency, module_id))
            return 0;

        for (size_t j = 0; j < i; ++j) {
            if (text_equal(dependency, operations->dependencies[j]))
                return 0;
        }
    }

    entry->operations = operations;
    entry->state = UNIVERSE_MODULE_RUNTIME_BOUND;
    entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_NONE;
    return 1;
}

static int start_entry(size_t index) {
    RuntimeEntry *entry = &entries[index];

    if (entry->state == UNIVERSE_MODULE_RUNTIME_READY)
        return 1;

    if (entry->state == UNIVERSE_MODULE_RUNTIME_STARTING) {
        entry->state = UNIVERSE_MODULE_RUNTIME_FAILED;
        entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_CYCLE;
        return 0;
    }

    if (!entry->operations ||
        entry->descriptor->state == UNIVERSE_MODULE_PLANNED) {
        entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_UNBOUND;
        return 0;
    }

    if (entry->state == UNIVERSE_MODULE_RUNTIME_FAILED)
        return 0;

    entry->state = UNIVERSE_MODULE_RUNTIME_STARTING;

    const UniverseModuleOps *operations = entry->operations;

    for (size_t i = 0; i < operations->dependency_count; ++i) {
        const int dependency_index =
            find_entry(operations->dependencies[i]);

        if (dependency_index < 0 ||
            !start_entry((size_t)dependency_index)) {
            entry->state = UNIVERSE_MODULE_RUNTIME_FAILED;
            entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_DEPENDENCY;
            return 0;
        }
    }

    if (!operations->initialize(operations->context)) {
        entry->state = UNIVERSE_MODULE_RUNTIME_FAILED;
        entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_INITIALIZE;
        return 0;
    }

    if (operations->self_test &&
        !operations->self_test(operations->context)) {
        if (operations->shutdown)
            operations->shutdown(operations->context);

        entry->state = UNIVERSE_MODULE_RUNTIME_FAILED;
        entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_SELF_TEST;
        return 0;
    }

    entry->state = UNIVERSE_MODULE_RUNTIME_READY;
    entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_NONE;
    return 1;
}

int universe_module_runtime_start(const char *module_id) {
    const int index = find_entry(module_id);
    if (index < 0)
        return 0;

    return start_entry((size_t)index);
}

int universe_module_runtime_start_all(void) {
    if (!runtime_ready)
        return 0;

    for (size_t i = 0; i < entry_count; ++i) {
        if (entries[i].operations && !start_entry(i))
            return 0;
    }

    return 1;
}

static int depends_on(const RuntimeEntry *entry, const char *module_id) {
    if (!entry->operations)
        return 0;

    for (size_t i = 0; i < entry->operations->dependency_count; ++i) {
        if (text_equal(entry->operations->dependencies[i], module_id))
            return 1;
    }

    return 0;
}

int universe_module_runtime_stop(const char *module_id) {
    const int index = find_entry(module_id);
    if (index < 0)
        return 0;

    RuntimeEntry *entry = &entries[index];

    if (entry->state != UNIVERSE_MODULE_RUNTIME_READY)
        return 0;

    /* A ready dependent must be stopped before its dependency. */
    for (size_t i = 0; i < entry_count; ++i) {
        if (i != (size_t)index &&
            entries[i].state == UNIVERSE_MODULE_RUNTIME_READY &&
            depends_on(&entries[i], module_id))
            return 0;
    }

    if (entry->operations->shutdown)
        entry->operations->shutdown(entry->operations->context);

    entry->state = UNIVERSE_MODULE_RUNTIME_BOUND;
    entry->last_error = UNIVERSE_MODULE_RUNTIME_ERROR_NONE;
    return 1;
}

int universe_module_runtime_get_info(const char *module_id,
                                     UniverseModuleRuntimeInfo *info_out) {
    const int index = find_entry(module_id);

    if (index < 0 || !info_out)
        return 0;

    info_out->descriptor = entries[index].descriptor;
    info_out->state = entries[index].state;
    info_out->last_error = entries[index].last_error;
    return 1;
}

size_t universe_module_runtime_count(UniverseModuleRuntimeState state) {
    if (!runtime_ready)
        return 0;

    size_t count = 0;
    for (size_t i = 0; i < entry_count; ++i) {
        if (entries[i].state == state)
            ++count;
    }

    return count;
}

size_t universe_module_runtime_bound_count(void) {
    if (!runtime_ready)
        return 0;

    size_t count = 0;
    for (size_t i = 0; i < entry_count; ++i) {
        if (entries[i].operations)
            ++count;
    }

    return count;
}
