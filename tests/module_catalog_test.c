#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "module.h"

static int nonempty(const char *text) {
    return text && text[0] != '\0';
}

int main(void) {
    size_t count = 0;
    const UniverseModuleDescriptor *const *entries =
        universe_module_catalog(&count);

    assert(entries != NULL);
    assert(count == UNIVERSE_MODULE_EXPECTED_COUNT);

    size_t active = 0;
    size_t experimental = 0;
    size_t planned = 0;

    for (size_t i = 0; i < count; ++i) {
        const UniverseModuleDescriptor *module = entries[i];
        assert(module != NULL);
        assert(nonempty(module->id));
        assert(nonempty(module->name));
        assert(nonempty(module->group));
        assert(nonempty(module->description));
        assert(nonempty(module->module_path));
        assert(strncmp(module->module_path, "kernel/modules/", 15) == 0);

        for (size_t j = i + 1; j < count; ++j)
            assert(strcmp(module->id, entries[j]->id) != 0);

        switch (module->state) {
            case UNIVERSE_MODULE_ACTIVE:
                ++active;
                assert(nonempty(module->implementation_path));
                break;
            case UNIVERSE_MODULE_EXPERIMENTAL:
                ++experimental;
                assert(nonempty(module->implementation_path));
                break;
            case UNIVERSE_MODULE_PLANNED:
                ++planned;
                assert(module->implementation_path != NULL);
                assert(module->implementation_path[0] == '\0');
                break;
            default:
                assert(0 && "unknown module state");
        }
    }

    assert(active > 0);
    assert(experimental > 0);
    assert(planned > 0);
    assert(active + experimental + planned == 100);

    printf("UniverseOS module catalogue: PASS (%zu total, %zu active, %zu experimental, %zu planned)\n",
           count, active, experimental, planned);
    return 0;
}
