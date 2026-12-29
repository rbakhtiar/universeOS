#include <stdint.h>
#include <stddef.h>

#include "memory.h"
#include "vfs.h"

#define VFS_MAX_NODES 128U
#define VFS_MAX_NAME 31U
#define VFS_MAX_PATH 255U
#define VFS_PAGE_SIZE 4096ULL
#define VFS_MAX_FILE_PAGES 16U
#define VFS_MAX_FILE_SIZE (VFS_PAGE_SIZE * VFS_MAX_FILE_PAGES)

typedef enum VfsNodeType {
    VFS_NODE_UNUSED = 0,
    VFS_NODE_DIRECTORY = 1,
    VFS_NODE_FILE = 2
} VfsNodeType;

typedef struct VfsNode {
    char name[VFS_MAX_NAME + 1U];
    uint16_t parent;
    uint8_t type;
    uint8_t active;
    uint64_t size;
    uint64_t pages[VFS_MAX_FILE_PAGES];
} VfsNode;

static VfsNode nodes[VFS_MAX_NODES];
static uint32_t node_count = 0;
static int vfs_ready = 0;

static size_t string_length(const char *value) {
    size_t length = 0;
    if (!value)
        return 0;
    while (value[length])
        ++length;
    return length;
}

static int component_is(const char *component, size_t length,
                        const char *literal) {
    size_t literal_length = string_length(literal);
    if (length != literal_length)
        return 0;

    for (size_t i = 0; i < length; ++i) {
        if (component[i] != literal[i])
            return 0;
    }

    return 1;
}

static int valid_component(const char *component, size_t length) {
    if (!component || length == 0 || length > VFS_MAX_NAME)
        return 0;

    if (component_is(component, length, ".") ||
        component_is(component, length, ".."))
        return 0;

    for (size_t i = 0; i < length; ++i) {
        if (component[i] == '/' || component[i] == '\\' || component[i] == ':')
            return 0;
    }

    return 1;
}

static int find_child(uint16_t parent, const char *name, size_t length) {
    for (uint32_t i = 1; i < node_count; ++i) {
        const VfsNode *node = &nodes[i];

        if (!node->active || node->parent != parent)
            continue;

        if (string_length(node->name) != length)
            continue;

        size_t j = 0;
        while (j < length && node->name[j] == name[j])
            ++j;

        if (j == length)
            return (int)i;
    }

    return -1;
}

static int resolve_path(const char *path) {
    if (!vfs_ready || !path || path[0] != '/')
        return -1;

    const size_t path_length = string_length(path);
    if (path_length > VFS_MAX_PATH)
        return -1;

    uint16_t current = 0;
    size_t position = 1;

    while (position < path_length) {
        while (position < path_length && path[position] == '/')
            ++position;

        if (position >= path_length)
            break;

        const size_t start = position;
        while (position < path_length && path[position] != '/')
            ++position;

        const size_t length = position - start;
        if (!valid_component(path + start, length))
            return -1;

        if (nodes[current].type != VFS_NODE_DIRECTORY)
            return -1;

        const int child = find_child(current, path + start, length);
        if (child < 0)
            return -1;

        current = (uint16_t)child;
    }

    return (int)current;
}

static int resolve_parent(const char *path,
                          uint16_t *parent_out,
                          char name_out[VFS_MAX_NAME + 1U]) {
    if (!vfs_ready || !path || path[0] != '/' ||
        !parent_out || !name_out)
        return 0;

    const size_t length = string_length(path);
    if (length < 2 || length > VFS_MAX_PATH || path[length - 1] == '/')
        return 0;

    size_t slash = length;
    while (slash > 0 && path[slash - 1] != '/')
        --slash;

    if (slash == 0 || slash >= length)
        return 0;

    const size_t name_length = length - slash;
    if (!valid_component(path + slash, name_length))
        return 0;

    char parent_path[VFS_MAX_PATH + 1U];
    if (slash == 1) {
        parent_path[0] = '/';
        parent_path[1] = '\0';
    } else {
        const size_t parent_length = slash - 1;
        for (size_t i = 0; i < parent_length; ++i)
            parent_path[i] = path[i];
        parent_path[parent_length] = '\0';
    }

    const int parent = resolve_path(parent_path);
    if (parent < 0 || nodes[parent].type != VFS_NODE_DIRECTORY)
        return 0;

    for (size_t i = 0; i < name_length; ++i)
        name_out[i] = path[slash + i];
    name_out[name_length] = '\0';

    *parent_out = (uint16_t)parent;
    return 1;
}

static int create_node(const char *path, VfsNodeType type) {
    uint16_t parent = 0;
    char name[VFS_MAX_NAME + 1U];

    if (!resolve_parent(path, &parent, name))
        return -1;

    const size_t name_length = string_length(name);
    if (find_child(parent, name, name_length) >= 0)
        return -1;

    if (node_count >= VFS_MAX_NODES)
        return -1;

    const uint32_t index = node_count++;
    VfsNode *node = &nodes[index];

    for (size_t i = 0; i <= name_length; ++i)
        node->name[i] = name[i];

    node->parent = parent;
    node->type = (uint8_t)type;
    node->active = 1;
    node->size = 0;

    for (uint32_t i = 0; i < VFS_MAX_FILE_PAGES; ++i)
        node->pages[i] = 0;

    return (int)index;
}

int universe_vfs_init(void) {
    if (vfs_ready)
        return 1;

    if (universe_memory_total_pages() == 0)
        return 0;

    /* nodes[] is zero-initialized .bss; root occupies slot zero. */
    nodes[0].name[0] = '/';
    nodes[0].name[1] = '\0';
    nodes[0].parent = 0;
    nodes[0].type = VFS_NODE_DIRECTORY;
    nodes[0].active = 1;
    nodes[0].size = 0;

    node_count = 1;
    vfs_ready = 1;
    return 1;
}

int universe_vfs_mkdir(const char *path) {
    return create_node(path, VFS_NODE_DIRECTORY) >= 0;
}

int universe_vfs_create_file(const char *path) {
    return create_node(path, VFS_NODE_FILE) >= 0;
}

int64_t universe_vfs_write(const char *path, uint64_t offset,
                           const void *buffer, uint64_t length) {
    const int index = resolve_path(path);
    if (index < 0 || nodes[index].type != VFS_NODE_FILE ||
        (!buffer && length != 0))
        return -1;

    if (offset > VFS_MAX_FILE_SIZE ||
        length > VFS_MAX_FILE_SIZE - offset)
        return -1;

    if (length == 0)
        return 0;

    const uint8_t *source = (const uint8_t *)buffer;
    VfsNode *node = &nodes[index];
    uint64_t written = 0;

    while (written < length) {
        const uint64_t position = offset + written;
        const uint32_t page_index = (uint32_t)(position / VFS_PAGE_SIZE);
        const uint32_t page_offset = (uint32_t)(position % VFS_PAGE_SIZE);

        if (page_index >= VFS_MAX_FILE_PAGES)
            break;

        if (node->pages[page_index] == 0) {
            node->pages[page_index] = universe_page_alloc_zero();
            if (node->pages[page_index] == 0)
                break;
        }

        uint8_t *destination =
            (uint8_t *)universe_phys_to_virt(node->pages[page_index]);
        if (!destination)
            break;

        uint64_t chunk = VFS_PAGE_SIZE - page_offset;
        if (chunk > length - written)
            chunk = length - written;

        for (uint64_t i = 0; i < chunk; ++i)
            destination[page_offset + i] = source[written + i];

        written += chunk;
    }

    /* Preserve any successfully written prefix if a later page allocation fails. */
    if (written != 0 && offset + written > node->size)
        node->size = offset + written;

    return written == 0 ? -1 : (int64_t)written;
}

int64_t universe_vfs_read(const char *path, uint64_t offset,
                          void *buffer, uint64_t length) {
    const int index = resolve_path(path);
    if (index < 0 || nodes[index].type != VFS_NODE_FILE ||
        (!buffer && length != 0))
        return -1;

    const VfsNode *node = &nodes[index];
    if (offset >= node->size || length == 0)
        return 0;

    uint64_t count = node->size - offset;
    if (count > length)
        count = length;

    uint8_t *destination = (uint8_t *)buffer;
    uint64_t copied = 0;

    while (copied < count) {
        const uint64_t position = offset + copied;
        const uint32_t page_index = (uint32_t)(position / VFS_PAGE_SIZE);
        const uint32_t page_offset = (uint32_t)(position % VFS_PAGE_SIZE);

        if (page_index >= VFS_MAX_FILE_PAGES)
            return copied ? (int64_t)copied : -1;

        uint64_t chunk = VFS_PAGE_SIZE - page_offset;
        if (chunk > count - copied)
            chunk = count - copied;

        if (node->pages[page_index] == 0) {
            /* Unallocated sparse pages read as zero bytes. */
            for (uint64_t i = 0; i < chunk; ++i)
                destination[copied + i] = 0;
        } else {
            const uint8_t *source =
                (const uint8_t *)universe_phys_to_virt(node->pages[page_index]);
            if (!source)
                return copied ? (int64_t)copied : -1;

            for (uint64_t i = 0; i < chunk; ++i)
                destination[copied + i] = source[page_offset + i];
        }

        copied += chunk;
    }

    return (int64_t)copied;
}

int universe_vfs_get_size(const char *path, uint64_t *size_out) {
    const int index = resolve_path(path);
    if (index < 0 || nodes[index].type != VFS_NODE_FILE || !size_out)
        return 0;

    *size_out = nodes[index].size;
    return 1;
}


int universe_vfs_truncate(const char *path, uint64_t new_size) {
    const int index = resolve_path(path);
    if (index < 0 || nodes[index].type != VFS_NODE_FILE ||
        new_size > VFS_MAX_FILE_SIZE)
        return 0;

    VfsNode *node = &nodes[index];
    const uint64_t retained_pages =
        (new_size + VFS_PAGE_SIZE - 1ULL) / VFS_PAGE_SIZE;

    /*
     * Zero the tail of the last retained page before changing size. This
     * prevents old bytes reappearing if the file is later extended.
     */
    const uint64_t tail_offset = new_size % VFS_PAGE_SIZE;
    if (tail_offset != 0 && retained_pages != 0) {
        const uint32_t last_page = (uint32_t)(retained_pages - 1ULL);
        if (node->pages[last_page] != 0) {
            uint8_t *page =
                (uint8_t *)universe_phys_to_virt(node->pages[last_page]);
            if (!page)
                return 0;

            for (uint64_t i = tail_offset; i < VFS_PAGE_SIZE; ++i)
                page[i] = 0;
        }
    }

    for (uint64_t i = retained_pages; i < VFS_MAX_FILE_PAGES; ++i) {
        if (node->pages[i] != 0) {
            if (!universe_page_free(node->pages[i]))
                return 0;
            node->pages[i] = 0;
        }
    }

    node->size = new_size;
    return 1;
}


int64_t universe_vfs_list(const char *path, char *buffer, uint64_t buffer_size) {
    const int directory = resolve_path(path);
    if (directory < 0 || nodes[directory].type != VFS_NODE_DIRECTORY ||
        !buffer || buffer_size == 0)
        return -1;

    uint64_t used = 0;
    int found = 0;

    for (uint32_t i = 1; i < node_count; ++i) {
        const VfsNode *node = &nodes[i];
        if (!node->active || node->parent != (uint16_t)directory)
            continue;

        const size_t name_length = string_length(node->name);
        const uint64_t separator = found ? 1ULL : 0ULL;
        if (used >= buffer_size ||
            separator + name_length > buffer_size - 1ULL - used)
            return -1;

        if (separator)
            buffer[used++] = ' ';
        for (size_t j = 0; j < name_length; ++j)
            buffer[used++] = node->name[j];

        found = 1;
    }

    buffer[used] = '\0';
    return (int64_t)used;
}
