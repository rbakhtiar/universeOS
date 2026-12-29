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
    assert(worker_pid && shell_pid && init_pid != worker_pid);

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

    assert(universe_process_activate(worker_pid));
    assert(universe_process_current_pid() == worker_pid);
    assert(universe_vmm_space_activate(worker_root));
    assert(universe_process_exit(worker_pid, 0x1234));
    assert(universe_process_current_pid() == 0);
    assert(universe_vmm_root_physical() != worker_root);
    assert(universe_process_get_info(worker_pid, &info));
    assert(info.state == UNIVERSE_PROCESS_ZOMBIE);
    assert(info.exit_code == 0x1234);
    assert(universe_process_activate(worker_pid) == 0);

    assert(universe_process_wait(init_pid, worker_pid, &exit_code) == 1);
    assert(exit_code == 0x1234);
    assert(universe_process_wait(init_pid, worker_pid, &exit_code) == -1);
    assert(universe_process_get_address_space(worker_pid) == 0);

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
