#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_PROCESS_MAX 32U
#define UNIVERSE_PROCESS_NAME_MAX 31U
#define UNIVERSE_PROCESS_MAX_PAGES 64U

typedef enum UniverseProcessState {
    UNIVERSE_PROCESS_UNUSED = 0,
    UNIVERSE_PROCESS_READY = 1,
    UNIVERSE_PROCESS_RUNNING = 2,
    UNIVERSE_PROCESS_ZOMBIE = 3
} UniverseProcessState;

typedef struct UniverseProcessInfo {
    uint32_t pid;
    uint32_t parent_pid;
    uint64_t address_space_root;
    int64_t exit_code;
    UniverseProcessState state;
    char name[UNIVERSE_PROCESS_NAME_MAX + 1U];
    uint64_t entry_point;
    uint64_t user_stack_pointer;
    uint32_t mapped_page_count;
    uint8_t image_loaded;
} UniverseProcessInfo;

/* Requires an initialized VMM. PID zero represents the kernel, not a process. */
int universe_process_init(void);
uint32_t universe_process_create(uint32_t parent_pid, const char *name);
/* Load a validated static x86-64 ELF64 ET_EXEC image and create its user stack. */
int universe_process_load_elf64(uint32_t pid, const void *image,
                               size_t image_size);
/* Activate a process address space; pid zero switches back to the kernel root. */
int universe_process_activate(uint32_t pid);
int universe_process_exit(uint32_t pid, int64_t exit_code);
/* Allocate a zeroed user page owned by the process and map it in its space. */
int universe_process_allocate_page(uint32_t pid, uint64_t virtual_address,
                                   uint64_t flags);
/* Unmap and release a page previously allocated through this API. */
int universe_process_free_page(uint32_t pid, uint64_t virtual_address);
/* Returns 1 when reaped, 0 while the child is alive, and -1 for invalid/error. */
int universe_process_wait(uint32_t parent_pid, uint32_t child_pid,
                          int64_t *exit_code_out);
int universe_process_get_info(uint32_t pid, UniverseProcessInfo *info_out);
uint64_t universe_process_get_address_space(uint32_t pid);
uint32_t universe_process_current_pid(void);
uint32_t universe_process_count(void);

#ifdef __cplusplus
}
#endif
