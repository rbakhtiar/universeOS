#include <stdint.h>
#include <stddef.h>

#include "process.h"
#include "memory.h"
#include "vmm.h"

#define PROCESS_PAGE_SIZE 4096ULL
#define PROCESS_USER_LIMIT (1ULL << 47)
#define PROCESS_USER_STACK_PAGES 4U
#define PROCESS_ELF_MAX_SEGMENTS 32U

typedef struct __attribute__((packed)) ProcessElf64Header {
    uint8_t ident[16];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint64_t entry;
    uint64_t program_header_offset;
    uint64_t section_header_offset;
    uint32_t flags;
    uint16_t header_size;
    uint16_t program_header_entry_size;
    uint16_t program_header_count;
    uint16_t section_header_entry_size;
    uint16_t section_header_count;
    uint16_t section_name_index;
} ProcessElf64Header;

typedef struct __attribute__((packed)) ProcessElf64ProgramHeader {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint64_t alignment;
} ProcessElf64ProgramHeader;

typedef struct ProcessElfLoadSegment {
    ProcessElf64ProgramHeader header;
    uint64_t page_start;
    uint64_t page_end;
} ProcessElfLoadSegment;

_Static_assert(sizeof(ProcessElf64Header) == 64,
               "ELF64 header layout must be 64 bytes");
_Static_assert(sizeof(ProcessElf64ProgramHeader) == 56,
               "ELF64 program header layout must be 56 bytes");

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
    ++processes[index].info.mapped_page_count;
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
    if (processes[index].info.mapped_page_count != 0)
        --processes[index].info.mapped_page_count;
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
        if (slot->info.mapped_page_count != 0)
            --slot->info.mapped_page_count;
    }
    return 1;
}

static void copy_bytes(uint8_t *destination, const uint8_t *source,
                       size_t length) {
    for (size_t i = 0; i < length; ++i)
        destination[i] = source[i];
}

static int image_range_valid(uint64_t offset, uint64_t length,
                             size_t image_size) {
    return offset <= (uint64_t)image_size &&
           length <= (uint64_t)image_size - offset;
}

static int power_of_two(uint64_t value) {
    return value != 0 && (value & (value - 1ULL)) == 0;
}

static int copy_to_process(uint64_t address_space, uint64_t destination,
                           const uint8_t *source, size_t length) {
    size_t copied = 0;
    while (copied < length) {
        const uint64_t current = destination + copied;
        uint64_t physical = 0;
        if (!universe_vmm_space_translate(address_space, current, &physical))
            return 0;
        const size_t page_offset = (size_t)(current & (PROCESS_PAGE_SIZE - 1ULL));
        size_t chunk = (size_t)PROCESS_PAGE_SIZE - page_offset;
        if (chunk > length - copied)
            chunk = length - copied;
        uint8_t *target = (uint8_t *)universe_phys_to_virt(physical);
        if (!target)
            return 0;
        copy_bytes(target, source + copied, chunk);
        copied += chunk;
    }
    return 1;
}

/*
 * Loads a deliberately narrow executable format: little-endian x86-64 ELF64
 * ET_EXEC with PT_LOAD segments only. Dynamic linking, interpreters, TLS,
 * relocations, and overlapping segment pages are rejected.
 */
int universe_process_load_elf64(uint32_t pid, const void *image,
                                size_t image_size) {
    if (!process_ready || !image ||
        image_size < sizeof(ProcessElf64Header) ||
        !universe_vmm_no_execute_enabled())
        return 0;

    const int index = find_slot(pid);
    if (index < 0)
        return 0;
    ProcessSlot *slot = &processes[index];
    if (slot->info.state == UNIVERSE_PROCESS_ZOMBIE ||
        slot->info.image_loaded || slot->info.mapped_page_count != 0)
        return 0;

    const uint8_t *bytes = (const uint8_t *)image;
    ProcessElf64Header header;
    copy_bytes((uint8_t *)&header, bytes, sizeof(header));

    if (header.ident[0] != 0x7F || header.ident[1] != 'E' ||
        header.ident[2] != 'L' || header.ident[3] != 'F' ||
        header.ident[4] != 2 || header.ident[5] != 1 ||
        header.ident[6] != 1 || header.type != 2 ||
        header.machine != 62 || header.version != 1 ||
        header.header_size < sizeof(ProcessElf64Header) ||
        header.program_header_entry_size !=
            sizeof(ProcessElf64ProgramHeader) ||
        header.program_header_count == 0 ||
        header.program_header_count > PROCESS_ELF_MAX_SEGMENTS ||
        header.program_header_offset < header.header_size ||
        !image_range_valid(header.program_header_offset,
            (uint64_t)header.program_header_count *
                sizeof(ProcessElf64ProgramHeader), image_size))
        return 0;

    const uint64_t stack_base =
        PROCESS_USER_LIMIT -
        ((uint64_t)PROCESS_USER_STACK_PAGES * PROCESS_PAGE_SIZE);
    ProcessElfLoadSegment segments[PROCESS_ELF_MAX_SEGMENTS];
    uint32_t segment_count = 0;
    uint64_t total_pages = PROCESS_USER_STACK_PAGES;
    int entry_is_executable = 0;

    for (uint32_t i = 0; i < header.program_header_count; ++i) {
        const uint64_t ph_offset = header.program_header_offset +
            (uint64_t)i * sizeof(ProcessElf64ProgramHeader);
        ProcessElf64ProgramHeader ph;
        copy_bytes((uint8_t *)&ph, bytes + ph_offset, sizeof(ph));

        if (ph.type == 2 || ph.type == 3 || ph.type == 7)
            return 0; /* PT_DYNAMIC, PT_INTERP, and PT_TLS are unsupported. */
        if (ph.type != 1)
            continue; /* Ignore non-load metadata such as PT_NOTE/PT_PHDR. */
        if (ph.memory_size == 0)
            continue;
        if ((ph.flags & ~7U) != 0 || !(ph.flags & 4U) ||
            ((ph.flags & 3U) == 3U) ||
            ph.file_size > ph.memory_size ||
            !image_range_valid(ph.offset, ph.file_size, image_size) ||
            ph.virtual_address < PROCESS_PAGE_SIZE ||
            ph.virtual_address >= stack_base ||
            ph.memory_size > stack_base - ph.virtual_address ||
            ((ph.virtual_address ^ ph.offset) & (PROCESS_PAGE_SIZE - 1ULL)) != 0 ||
            (ph.alignment > 1 &&
             (!power_of_two(ph.alignment) ||
              ((ph.virtual_address - ph.offset) & (ph.alignment - 1ULL)) != 0)))
            return 0;
        if ((ph.flags & 1U) && ph.file_size == 0)
            return 0;

        const uint64_t end = ph.virtual_address + ph.memory_size;
        const uint64_t page_start =
            ph.virtual_address & ~(PROCESS_PAGE_SIZE - 1ULL);
        const uint64_t page_end =
            (end + PROCESS_PAGE_SIZE - 1ULL) &
            ~(PROCESS_PAGE_SIZE - 1ULL);
        if (page_end > stack_base || page_end <= page_start)
            return 0;

        for (uint32_t j = 0; j < segment_count; ++j) {
            if (page_start < segments[j].page_end &&
                segments[j].page_start < page_end)
                return 0; /* Avoid ambiguous shared-page permissions. */
        }

        const uint64_t segment_pages =
            (page_end - page_start) / PROCESS_PAGE_SIZE;
        if (segment_pages > UNIVERSE_PROCESS_MAX_PAGES - total_pages)
            return 0;
        total_pages += segment_pages;

        if ((ph.flags & 1U) &&
            header.entry >= ph.virtual_address && header.entry < end)
            entry_is_executable = 1;

        segments[segment_count].header = ph;
        segments[segment_count].page_start = page_start;
        segments[segment_count].page_end = page_end;
        ++segment_count;
    }

    if (segment_count == 0 || !entry_is_executable ||
        total_pages > UNIVERSE_PROCESS_MAX_PAGES)
        return 0;

    for (uint32_t i = 0; i < segment_count; ++i) {
        const ProcessElfLoadSegment *segment = &segments[i];
        const uint32_t flags = segment->header.flags;
        uint64_t page_flags = UNIVERSE_VMM_USER;
        if (flags & 2U)
            page_flags |= UNIVERSE_VMM_WRITE | UNIVERSE_VMM_NO_EXECUTE;
        else if (!(flags & 1U))
            page_flags |= UNIVERSE_VMM_NO_EXECUTE;

        for (uint64_t va = segment->page_start;
             va < segment->page_end; va += PROCESS_PAGE_SIZE) {
            if (!universe_process_allocate_page(pid, va, page_flags)) {
                (void)release_process_pages(slot);
                return 0;
            }
        }
    }

    for (uint32_t i = 0; i < PROCESS_USER_STACK_PAGES; ++i) {
        const uint64_t stack_page =
            stack_base + (uint64_t)i * PROCESS_PAGE_SIZE;
        if (!universe_process_allocate_page(
                pid, stack_page,
                UNIVERSE_VMM_USER | UNIVERSE_VMM_WRITE |
                UNIVERSE_VMM_NO_EXECUTE)) {
            (void)release_process_pages(slot);
            return 0;
        }
    }

    for (uint32_t i = 0; i < segment_count; ++i) {
        const ProcessElf64ProgramHeader *ph = &segments[i].header;
        if (ph->file_size != 0 &&
            !copy_to_process(slot->info.address_space_root,
                             ph->virtual_address,
                             bytes + ph->offset,
                             (size_t)ph->file_size)) {
            (void)release_process_pages(slot);
            return 0;
        }
    }

    slot->info.entry_point = header.entry;
    slot->info.user_stack_pointer = PROCESS_USER_LIMIT - 16ULL;
    slot->info.image_loaded = 1;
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
