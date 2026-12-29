#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* In-memory VFS: absolute paths, directories, and bounded regular files. */
int universe_vfs_init(void);
int universe_vfs_mkdir(const char *path);
int universe_vfs_create_file(const char *path);
int64_t universe_vfs_write(const char *path, uint64_t offset,
                           const void *buffer, uint64_t length);
int64_t universe_vfs_read(const char *path, uint64_t offset,
                          void *buffer, uint64_t length);
int universe_vfs_get_size(const char *path, uint64_t *size_out);
int universe_vfs_truncate(const char *path, uint64_t new_size);
int64_t universe_vfs_list(const char *path, char *buffer, uint64_t buffer_size);

#ifdef __cplusplus
}
#endif
