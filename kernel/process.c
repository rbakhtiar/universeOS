#include <stdint.h>
#include <stddef.h>

#include "process.h"
#include "memory.h"
#include "vmm.h"

typedef struct ProcessPage {
    uint64_t virtual_address;
    uint64_t physical_address;
    uint8_t mapped;
} ProcessPage;

typedef struct ProcessSlot {
    UniverseProcessInfo info;
    ProcessPage pages[UNIVERSE_PROCESS_MAX_PAGES];
    uint8_t active;
} ProcessSlot;

static ProcessSlot processes[UNIVERSE_PROCESS_MAX];
static uint32_t next_pid = 1;
static uint32_t current_pid = 0;
static uint64_t kernel_root = 0;
static int process_ready = 0;

static int find_slot(uint32_t pid) {
    if (pid == 0)
        return -1;
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX; ++i) {
        if (processes[i].active && processes[i].info.pid == pid)
            return (int)i;
    }
    return -1;
}

static int valid_name(const char *name, size_t *length_out) {
    if (!name || !length_out)
        return 0;
    size_t length = 0;
    while (name[length]) {
        const unsigned char c = (unsigned char)name[length];
        if (c < 0x21 || c > 0x7E || c == '/' || c == '\\')
            return 0;
        if (++length > UNIVERSE_PROCESS_NAME_MAX)
            return 0;
    }
    if (length == 0)
        return 0;
    *length_out = length;
    return 1;
}

static uint32_t allocate_pid(void) {
    /* At most 32 PIDs are live, so 33 collision checks are sufficient. */
    for (uint32_t attempt = 0; attempt <= UNIVERSE_PROCESS_MAX; ++attempt) {
        uint32_t candidate = next_pid++;
        if (next_pid == 0)
            next_pid = 1;
        if (candidate != 0 && find_slot(candidate) < 0)
            return candidate;
    }
    return 0;
}

static void clear_slot(ProcessSlot *slot) {
    if (!slot)
        return;
    for (size_t i = 0; i < sizeof(slot->info); ++i)
        ((uint8_t *)&slot->info)[i] = 0;
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX_PAGES; ++i) {
        slot->pages[i].virtual_address = 0;
        slot->pages[i].physical_address = 0;
        slot->pages[i].mapped = 0;
    }
    slot->active = 0;
}

int universe_process_init(void) {
    if (process_ready)
        return 1;

    kernel_root = universe_vmm_root_physical();
    if (kernel_root == 0)
        return 0;

    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX; ++i)
        clear_slot(&processes[i]);
    next_pid = 1;
    current_pid = 0;
    process_ready = 1;
    return 1;
}

uint32_t universe_process_create(uint32_t parent_pid, const char *name) {
    if (!process_ready)
        return 0;

    if (parent_pid != 0) {
        const int parent = find_slot(parent_pid);
        if (parent < 0 ||
            processes[parent].info.state == UNIVERSE_PROCESS_ZOMBIE)
            return 0;
    }

    size_t name_length = 0;
    if (!valid_name(name, &name_length))
        return 0;

    ProcessSlot *slot = 0;
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX; ++i) {
        if (!processes[i].active) {
            slot = &processes[i];
            break;
        }
    }
    if (!slot)
        return 0;

    const uint32_t pid = allocate_pid();
    if (pid == 0)
        return 0;

    const uint64_t address_space = universe_vmm_space_create();
    if (address_space == 0)
        return 0;

    clear_slot(slot);
    slot->active = 1;
    slot->info.pid = pid;
    slot->info.parent_pid = parent_pid;
    slot->info.address_space_root = address_space;
    slot->info.exit_code = 0;
    slot->info.state = UNIVERSE_PROCESS_READY;
    for (size_t i = 0; i < name_length; ++i)
        slot->info.name[i] = name[i];
    slot->info.name[name_length] = '\0';
    return pid;
}

int universe_process_activate(uint32_t pid) {
    if (!process_ready)
        return 0;

    if (pid == 0) {
        if (!universe_vmm_space_activate(kernel_root))
            return 0;
        const int old = find_slot(current_pid);
        if (old >= 0 && processes[old].info.state == UNIVERSE_PROCESS_RUNNING)
            processes[old].info.state = UNIVERSE_PROCESS_READY;
        current_pid = 0;
        return 1;
    }

    const int target = find_slot(pid);
    if (target < 0 ||
        processes[target].info.state == UNIVERSE_PROCESS_ZOMBIE)
        return 0;
    if (pid == current_pid)
        return 1;

    if (!universe_vmm_space_activate(
            processes[target].info.address_space_root))
        return 0;

    const int old = find_slot(current_pid);
    if (old >= 0 && processes[old].info.state == UNIVERSE_PROCESS_RUNNING)
        processes[old].info.state = UNIVERSE_PROCESS_READY;

    processes[target].info.state = UNIVERSE_PROCESS_RUNNING;
    current_pid = pid;
    return 1;
}

int universe_process_exit(uint32_t pid, int64_t exit_code) {
    if (!process_ready)
        return 0;
    const int index = find_slot(pid);
    if (index < 0 || processes[index].info.state == UNIVERSE_PROCESS_ZOMBIE)
        return 0;

    if (pid == current_pid) {
        if (!universe_vmm_space_activate(kernel_root))
            return 0;
        current_pid = 0;
    }

    /* Reparent live children to the kernel so they remain reapable. */
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX; ++i) {
        if (processes[i].active &&
            processes[i].info.parent_pid == pid)
            processes[i].info.parent_pid = 0;
    }

    processes[index].info.exit_code = exit_code;
    processes[index].info.state = UNIVERSE_PROCESS_ZOMBIE;
    return 1;
}

static int find_process_page(ProcessSlot *slot, uint64_t virtual_address) {
    if (!slot)
        return -1;
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX_PAGES; ++i) {
        if (slot->pages[i].physical_address != 0 &&
            slot->pages[i].virtual_address == virtual_address)
            return (int)i;
    }
    return -1;
}

int universe_process_allocate_page(uint32_t pid, uint64_t virtual_address,
                                   uint64_t flags) {
    if (!process_ready || !(flags & UNIVERSE_VMM_USER) ||
        (flags & UNIVERSE_VMM_GLOBAL))
        return 0;
    const int index = find_slot(pid);
    if (index < 0 ||
        processes[index].info.state == UNIVERSE_PROCESS_ZOMBIE ||
        find_process_page(&processes[index], virtual_address) >= 0)
        return 0;

    ProcessPage *record = 0;
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX_PAGES; ++i) {
        if (processes[index].pages[i].physical_address == 0) {
            record = &processes[index].pages[i];
            break;
        }
    }
    if (!record)
        return 0;

    const uint64_t physical = universe_page_alloc_zero();
    if (!physical)
        return 0;
    if (!universe_vmm_space_map_page(
            processes[index].info.address_space_root,
            virtual_address, physical, flags)) {
        (void)universe_page_free(physical);
        return 0;
    }

    record->virtual_address = virtual_address;
    record->physical_address = physical;
    record->mapped = 1;
    return 1;
}

int universe_process_free_page(uint32_t pid, uint64_t virtual_address) {
    if (!process_ready)
        return 0;
    const int index = find_slot(pid);
    if (index < 0)
        return 0;
    const int page_index =
        find_process_page(&processes[index], virtual_address);
    if (page_index < 0)
        return 0;

    ProcessPage *record = &processes[index].pages[page_index];
    if (record->mapped) {
        uint64_t unmapped = 0;
        if (!universe_vmm_space_unmap_page(
                processes[index].info.address_space_root,
                virtual_address, &unmapped) ||
            unmapped != record->physical_address)
            return 0;
        record->mapped = 0;
    }

    if (!universe_page_free(record->physical_address))
        return 0;
    record->virtual_address = 0;
    record->physical_address = 0;
    record->mapped = 0;
    return 1;
}

static int release_process_pages(ProcessSlot *slot) {
    if (!slot)
        return 0;
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX_PAGES; ++i) {
        ProcessPage *record = &slot->pages[i];
        if (record->physical_address == 0)
            continue;
        if (record->mapped) {
            uint64_t unmapped = 0;
            if (!universe_vmm_space_unmap_page(
                    slot->info.address_space_root,
                    record->virtual_address, &unmapped) ||
                unmapped != record->physical_address)
                return 0;
            record->mapped = 0;
        }
        if (!universe_page_free(record->physical_address))
            return 0;
        record->virtual_address = 0;
        record->physical_address = 0;
    }
    return 1;
}

int universe_process_wait(uint32_t parent_pid, uint32_t child_pid,
                          int64_t *exit_code_out) {
    if (!process_ready || child_pid == 0)
        return -1;

    if (parent_pid != 0) {
        const int parent = find_slot(parent_pid);
        if (parent < 0 ||
            processes[parent].info.state == UNIVERSE_PROCESS_ZOMBIE)
            return -1;
    }

    const int child = find_slot(child_pid);
    if (child < 0 || processes[child].info.parent_pid != parent_pid)
        return -1;
    if (processes[child].info.state != UNIVERSE_PROCESS_ZOMBIE)
        return 0;
    if (child_pid == current_pid)
        return -1;

    ProcessSlot *child_slot = &processes[child];
    if (!release_process_pages(child_slot))
        return -1;

    const uint64_t address_space = child_slot->info.address_space_root;
    if (!universe_vmm_space_destroy(address_space))
        return -1;

    if (exit_code_out)
        *exit_code_out = processes[child].info.exit_code;
    clear_slot(&processes[child]);
    return 1;
}

int universe_process_get_info(uint32_t pid, UniverseProcessInfo *info_out) {
    if (!process_ready || !info_out)
        return 0;
    const int index = find_slot(pid);
    if (index < 0)
        return 0;
    *info_out = processes[index].info;
    return 1;
}

uint64_t universe_process_get_address_space(uint32_t pid) {
    if (!process_ready)
        return 0;
    const int index = find_slot(pid);
    return index < 0 ? 0 : processes[index].info.address_space_root;
}

uint32_t universe_process_current_pid(void) {
    return process_ready ? current_pid : 0;
}

uint32_t universe_process_count(void) {
    if (!process_ready)
        return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < UNIVERSE_PROCESS_MAX; ++i)
        count += processes[i].active ? 1U : 0U;
    return count;
}
