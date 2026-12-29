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
