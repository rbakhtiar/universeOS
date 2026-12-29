#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#include "memory.h"
#include "vfs.h"

#define TEST_PAGE_COUNT 64ULL
#define TEST_DATA_SIZE 9000ULL

static uint8_t backing[TEST_PAGE_COUNT * UNIVERSE_MEMORY_PAGE_SIZE]
    __attribute__((aligned(UNIVERSE_MEMORY_PAGE_SIZE)));

static uint8_t source[TEST_DATA_SIZE];
static uint8_t destination[TEST_DATA_SIZE];

static void setup_vfs(void) {
    universe_memory_init();
    universe_memory_add_region(0x1000,
        TEST_PAGE_COUNT * UNIVERSE_MEMORY_PAGE_SIZE);

    const uintptr_t offset = (uintptr_t)backing - 0x1000;
    universe_memory_set_hhdm_offset((uint64_t)offset);

    assert(universe_vfs_init() == 1);
}

static void test_directories_and_paths(void) {
    assert(universe_vfs_mkdir("/etc") == 1);
    assert(universe_vfs_mkdir("/etc/logs") == 1);
    assert(universe_vfs_mkdir("/etc") == 0);
    assert(universe_vfs_create_file("/etc/../escape") == 0);
    assert(universe_vfs_create_file("/missing/file") == 0);
    assert(universe_vfs_create_file("/etc//") == 0);
    assert(universe_vfs_create_file("/etc/boot.txt") == 1);
    assert(universe_vfs_create_file("/etc/boot.txt") == 0);
}

static void test_file_io_across_pages(void) {
    for (size_t i = 0; i < TEST_DATA_SIZE; ++i)
        source[i] = (uint8_t)((i * 37U + 11U) & 0xFFU);

    const int64_t written =
        universe_vfs_write("/etc/boot.txt", 0, source, TEST_DATA_SIZE);
    assert(written == (int64_t)TEST_DATA_SIZE);

    uint64_t size = 0;
    assert(universe_vfs_get_size("/etc/boot.txt", &size) == 1);
    assert(size == TEST_DATA_SIZE);

    const int64_t read =
        universe_vfs_read("/etc/boot.txt", 0, destination, TEST_DATA_SIZE);
    assert(read == (int64_t)TEST_DATA_SIZE);

    for (size_t i = 0; i < TEST_DATA_SIZE; ++i)
        assert(source[i] == destination[i]);

    assert(universe_vfs_read("/etc/boot.txt", TEST_DATA_SIZE,
                             destination, 16) == 0);
}

static void test_offset_writes_and_limits(void) {
    const uint8_t tail[] = {0xA1, 0xB2, 0xC3, 0xD4};
    assert(universe_vfs_write("/etc/boot.txt", 100, tail, sizeof(tail)) == 4);

    uint8_t check[4] = {};
    assert(universe_vfs_read("/etc/boot.txt", 100, check, sizeof(check)) == 4);
    for (size_t i = 0; i < sizeof(tail); ++i)
        assert(check[i] == tail[i]);

    assert(universe_vfs_write("/etc/boot.txt", 65535, tail, sizeof(tail)) == -1);
    assert(universe_vfs_write("/etc", 0, tail, sizeof(tail)) == -1);
    assert(universe_vfs_read("/etc", 0, check, sizeof(check)) == -1);
}


static void test_directory_listing(void) {
    char listing[64] = {};
    assert(universe_vfs_list("/etc", listing, sizeof(listing)) > 0);
    assert(listing[0] == 'l');
    assert(listing[5] == 'b');
    assert(universe_vfs_list("/etc/boot.txt", listing, sizeof(listing)) == -1);
    assert(universe_vfs_list("/etc", listing, 1) == -1);

    char root_listing[64] = {};
    assert(universe_vfs_list("/", root_listing, sizeof(root_listing)) == 3);
    assert(root_listing[0] == 'e');
    assert(root_listing[1] == 't');
    assert(root_listing[2] == 'c');
}



static void test_sparse_files_and_truncate(void) {
    assert(universe_vfs_create_file("/etc/sparse.bin") == 1);

    const uint8_t marker[] = {0xD1, 0xD2, 0xD3};
    assert(universe_vfs_write("/etc/sparse.bin", 5000,
                              marker, sizeof(marker)) == 3);

    uint8_t sparse_read[5003];
    for (size_t i = 0; i < sizeof(sparse_read); ++i)
        sparse_read[i] = 0xFF;

    assert(universe_vfs_read("/etc/sparse.bin", 0,
                             sparse_read, sizeof(sparse_read)) == 5003);
    for (size_t i = 0; i < 5000; ++i)
        assert(sparse_read[i] == 0);
    for (size_t i = 0; i < sizeof(marker); ++i)
        assert(sparse_read[5000 + i] == marker[i]);

    assert(universe_vfs_truncate("/etc/sparse.bin", 100) == 1);

    uint64_t size = 0;
    assert(universe_vfs_get_size("/etc/sparse.bin", &size) == 1);
    assert(size == 100);

    /* Extending after shrinking must expose zeros, not old tail bytes. */
    assert(universe_vfs_truncate("/etc/sparse.bin", 200) == 1);
    uint8_t expanded[200];
    for (size_t i = 0; i < sizeof(expanded); ++i)
        expanded[i] = 0xFF;

    assert(universe_vfs_read("/etc/sparse.bin", 0,
                             expanded, sizeof(expanded)) == 200);
    for (size_t i = 0; i < sizeof(expanded); ++i)
        assert(expanded[i] == 0);

    assert(universe_vfs_truncate("/etc/sparse.bin", 0) == 1);
    assert(universe_vfs_get_size("/etc/sparse.bin", &size) == 1);
    assert(size == 0);
    assert(universe_vfs_read("/etc/sparse.bin", 0, expanded, 1) == 0);
}

static void test_overwrite_truncates_old_content(void) {
    const char shorter[] = "tiny";
    assert(universe_vfs_truncate("/etc/boot.txt", 0) == 1);
    assert(universe_vfs_write("/etc/boot.txt", 0,
                              shorter, sizeof(shorter) - 1) == 4);

    uint64_t size = 0;
    assert(universe_vfs_get_size("/etc/boot.txt", &size) == 1);
    assert(size == 4);

    char output[16] = {};
    assert(universe_vfs_read("/etc/boot.txt", 0, output, sizeof(output)) == 4);
    assert(output[0] == 't' && output[1] == 'i' &&
           output[2] == 'n' && output[3] == 'y');
}

int main(void) {
    setup_vfs();
    test_directories_and_paths();
    test_file_io_across_pages();
    test_offset_writes_and_limits();
    test_directory_listing();
    test_sparse_files_and_truncate();
    test_overwrite_truncates_old_content();

    puts("UniverseOS VFS tests: PASS");
    return 0;
}
