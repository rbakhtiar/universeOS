#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "memory.h"
#include "vmm.h"
#include "process.h"

#define TEST_PAGE_COUNT 64ULL
#define TEST_BACKING_BYTES (TEST_PAGE_COUNT * UNIVERSE_MEMORY_PAGE_SIZE)

static uint8_t backing[TEST_BACKING_BYTES]
    __attribute__((aligned(UNIVERSE_MEMORY_PAGE_SIZE)));

#define TEST_PTE_ADDRESS_MASK 0x000FFFFFFFFFF000ULL

static uint64_t read_leaf_entry_in_root(uint64_t root, uint64_t virtual_address) {
    uint64_t *pml4 =
        (uint64_t *)universe_phys_to_virt(root);
    const uint16_t i4 = (virtual_address >> 39) & 0x1FF;
    const uint16_t i3 = (virtual_address >> 30) & 0x1FF;
    const uint16_t i2 = (virtual_address >> 21) & 0x1FF;
    const uint16_t i1 = (virtual_address >> 12) & 0x1FF;
    uint64_t *pdpt = (uint64_t *)universe_phys_to_virt(
        pml4[i4] & TEST_PTE_ADDRESS_MASK);
    uint64_t *pd = (uint64_t *)universe_phys_to_virt(
        pdpt[i3] & TEST_PTE_ADDRESS_MASK);
    uint64_t *pt = (uint64_t *)universe_phys_to_virt(
        pd[i2] & TEST_PTE_ADDRESS_MASK);
    return pt[i1];
}

static void setup(void) {
    universe_memory_init();
    universe_memory_add_region(0x1000, TEST_BACKING_BYTES);
    const uintptr_t offset = (uintptr_t)backing - 0x1000;
    universe_memory_set_hhdm_offset((uint64_t)offset);
    const uint64_t root = universe_page_alloc_zero();
    assert(root == 0x1000);
    universe_vmm_test_set_cr3(root);
    assert(universe_vmm_init());
    assert(universe_process_init());
}


typedef struct __attribute__((packed)) TestElf64Header {
    uint8_t ident[16];
    uint16_t type, machine;
    uint32_t version;
    uint64_t entry, phoff, shoff;
    uint32_t flags;
    uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
} TestElf64Header;

typedef struct __attribute__((packed)) TestElf64ProgramHeader {
    uint32_t type, flags;
    uint64_t offset, vaddr, paddr, filesz, memsz, align;
} TestElf64ProgramHeader;

static uint8_t elf_fixture[0x3000] __attribute__((aligned(16)));

static size_t build_test_elf64(void) {
    for (size_t i = 0; i < sizeof(elf_fixture); ++i)
        elf_fixture[i] = 0;

    TestElf64Header *header = (TestElf64Header *)elf_fixture;
    header->ident[0] = 0x7F;
    header->ident[1] = 'E';
    header->ident[2] = 'L';
    header->ident[3] = 'F';
    header->ident[4] = 2;
    header->ident[5] = 1;
    header->ident[6] = 1;
    header->type = 2;
    header->machine = 62;
    header->version = 1;
    header->entry = 0x400123;
    header->phoff = sizeof(TestElf64Header);
    header->ehsize = sizeof(TestElf64Header);
    header->phentsize = sizeof(TestElf64ProgramHeader);
    header->phnum = 2;

    TestElf64ProgramHeader *program =
        (TestElf64ProgramHeader *)(elf_fixture + header->phoff);
    program[0].type = 1;
    program[0].flags = 5; /* PF_R | PF_X */
    program[0].offset = 0x1123;
    program[0].vaddr = 0x400123;
    program[0].paddr = 0x400123;
    program[0].filesz = 4;
    program[0].memsz = 0x700;
    program[0].align = 0x1000;

    program[1].type = 1;
    program[1].flags = 6; /* PF_R | PF_W */
    program[1].offset = 0x2100;
    program[1].vaddr = 0x600100;
    program[1].paddr = 0x600100;
    program[1].filesz = 5;
    program[1].memsz = 0x1F00;
    program[1].align = 0x1000;

    elf_fixture[0x1123] = 0xB8;
    elf_fixture[0x1124] = 0x2A;
    elf_fixture[0x1125] = 0x00;
    elf_fixture[0x1126] = 0x00;
    elf_fixture[0x2100] = 1;
    elf_fixture[0x2101] = 2;
    elf_fixture[0x2102] = 3;
    elf_fixture[0x2103] = 4;
    elf_fixture[0x2104] = 5;
    return 0x2105;
}

static void test_process_lifecycle(void) {
    setup();
    assert(universe_process_count() == 0);
    assert(universe_process_current_pid() == 0);

    const uint32_t init_pid = universe_process_create(0, "init");
    assert(init_pid != 0);
    const uint32_t worker_pid = universe_process_create(init_pid, "worker");
    const uint32_t shell_pid = universe_process_create(0, "shell");
    const uint32_t orphan_pid = universe_process_create(worker_pid, "orphan-child");
    assert(worker_pid && shell_pid && orphan_pid && init_pid != worker_pid);

    const size_t elf_size = build_test_elf64();
    assert(universe_process_load_elf64(shell_pid, elf_fixture, elf_size));
    assert(!universe_process_load_elf64(shell_pid, elf_fixture, elf_size));
    UniverseProcessInfo shell_info = {};
    assert(universe_process_get_info(shell_pid, &shell_info));
    assert(shell_info.image_loaded == 1);
    assert(shell_info.entry_point == 0x400123);
    assert(shell_info.user_stack_pointer == (1ULL << 47) - 16ULL);
    assert(shell_info.mapped_page_count == 7);

    const uint64_t shell_root =
        universe_process_get_address_space(shell_pid);
    uint64_t physical = 0;
    assert(universe_vmm_space_translate(shell_root, 0x400123, &physical));
    const uint8_t *code =
        (const uint8_t *)universe_phys_to_virt(physical);
    assert(code && code[0] == 0xB8 && code[1] == 0x2A);
    assert((read_leaf_entry_in_root(shell_root, 0x400000) &
            (1ULL << 63)) == 0);
    assert((read_leaf_entry_in_root(shell_root, 0x400000) &
            UNIVERSE_VMM_WRITE) == 0);

    assert(universe_vmm_space_translate(shell_root, 0x600100, &physical));
    const uint8_t *data =
        (const uint8_t *)universe_phys_to_virt(physical);
    assert(data && data[0] == 1 && data[4] == 5);
    assert(universe_vmm_space_translate(shell_root, 0x600105, &physical));
    assert(*(const uint8_t *)universe_phys_to_virt(physical) == 0);
    assert(universe_vmm_space_translate(shell_root, 0x601000, &physical));
    assert(*(const uint8_t *)universe_phys_to_virt(physical) == 0);
    assert((read_leaf_entry_in_root(shell_root, 0x600000) &
            (1ULL << 63)) != 0);
    assert((read_leaf_entry_in_root(shell_root, 0x600000) &
            UNIVERSE_VMM_WRITE) != 0);

    const uint64_t stack_base = (1ULL << 47) -
        (4ULL * UNIVERSE_MEMORY_PAGE_SIZE);
    assert(universe_vmm_space_translate(
        shell_root, shell_info.user_stack_pointer - 1, &physical));
    assert((read_leaf_entry_in_root(shell_root, stack_base) &
            (1ULL << 63)) != 0);
    assert((read_leaf_entry_in_root(shell_root, stack_base) &
            UNIVERSE_VMM_WRITE) != 0);

    const uint32_t bad_elf_pid =
        universe_process_create(0, "bad-elf");
    assert(bad_elf_pid != 0);
    TestElf64ProgramHeader *bad_program =
        (TestElf64ProgramHeader *)(elf_fixture +
            ((TestElf64Header *)elf_fixture)->phoff);
    bad_program[0].flags |= 2U; /* Reject writable+executable segment. */
    assert(!universe_process_load_elf64(
        bad_elf_pid, elf_fixture, elf_size));
    UniverseProcessInfo bad_info = {};
    assert(universe_process_get_info(bad_elf_pid, &bad_info));
    assert(!bad_info.image_loaded && bad_info.mapped_page_count == 0);
    assert(universe_process_exit(bad_elf_pid, -1));
    int64_t bad_exit = 0;
    assert(universe_process_wait(0, bad_elf_pid, &bad_exit) == 1);
    assert(bad_exit == -1);
    (void)build_test_elf64();

    assert(universe_process_create(9999, "orphan") == 0);
    assert(universe_process_create(init_pid, "") == 0);
    assert(universe_process_create(init_pid, "bad/name") == 0);
    assert(universe_process_create(init_pid,
        "this-process-name-is-far-too-long-for-the-table") == 0);

    UniverseProcessInfo info = {};
    assert(universe_process_get_info(worker_pid, &info));
    assert(info.pid == worker_pid);
    assert(info.parent_pid == init_pid);
    assert(info.state == UNIVERSE_PROCESS_READY);
    assert(info.name[0] == 'w' && info.name[5] == 'r');
    const uint64_t worker_root = universe_process_get_address_space(worker_pid);
    assert(worker_root != 0);

    int64_t exit_code = -1;
    assert(universe_process_wait(init_pid, worker_pid, &exit_code) == 0);
    assert(universe_process_wait(shell_pid, worker_pid, &exit_code) == -1);

    const uint64_t worker_va = 0x0000000020000000ULL;
    const uint64_t cleanup_va = 0x0000000020001000ULL;
    assert(universe_process_allocate_page(
        worker_pid, worker_va, UNIVERSE_VMM_USER | UNIVERSE_VMM_WRITE |
        UNIVERSE_VMM_NO_EXECUTE));
    uint64_t worker_pa = 0;
    assert(universe_vmm_space_translate(worker_root, worker_va, &worker_pa));
    uint8_t *worker_memory = (uint8_t *)universe_phys_to_virt(worker_pa);
    assert(worker_memory != 0);
    worker_memory[0] = 0xA5;
    assert(worker_memory[0] == 0xA5);
    assert(!universe_process_allocate_page(
        worker_pid, worker_va, UNIVERSE_VMM_USER));
    assert(universe_process_free_page(worker_pid, worker_va));
    assert(!universe_process_free_page(worker_pid, worker_va));

    /* Leave one owned frame mapped; wait() must release it during reaping. */
    assert(universe_process_allocate_page(
        worker_pid, cleanup_va, UNIVERSE_VMM_USER | UNIVERSE_VMM_WRITE |
        UNIVERSE_VMM_NO_EXECUTE));
    assert(universe_process_activate(worker_pid));
    assert(universe_process_current_pid() == worker_pid);
    assert(universe_process_exit(worker_pid, 0x1234));
    assert(universe_process_current_pid() == 0);
    assert(universe_vmm_root_physical() != worker_root);
    assert(universe_process_get_info(worker_pid, &info));
    assert(info.state == UNIVERSE_PROCESS_ZOMBIE);
    assert(info.exit_code == 0x1234);
    assert(universe_process_activate(worker_pid) == 0);

    UniverseProcessInfo orphan_info = {};
    assert(universe_process_get_info(orphan_pid, &orphan_info));
    assert(orphan_info.parent_pid == 0);
    assert(universe_process_wait(init_pid, worker_pid, &exit_code) == 1);
    assert(exit_code == 0x1234);
    assert(universe_process_wait(init_pid, worker_pid, &exit_code) == -1);
    assert(universe_process_get_address_space(worker_pid) == 0);
    assert(universe_process_exit(orphan_pid, 3));
    assert(universe_process_wait(0, orphan_pid, &exit_code) == 1);
    assert(exit_code == 3);

    assert(universe_process_activate(shell_pid));
    assert(universe_process_exit(shell_pid, -7));
    assert(universe_process_wait(0, shell_pid, &exit_code) == 1);
    assert(exit_code == -7);

    assert(universe_process_exit(init_pid, 0));
    assert(universe_process_wait(0, init_pid, &exit_code) == 1);
    assert(exit_code == 0);
    assert(universe_process_count() == 0);
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT - 1);
}

int main(void) {
    test_process_lifecycle();
    puts("UniverseOS process manager tests: PASS");
    return 0;
}
