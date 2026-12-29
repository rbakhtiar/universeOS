#include "module.h"

extern const UniverseModuleDescriptor universe_module_core_boot;
extern const UniverseModuleDescriptor universe_module_core_cpu;
extern const UniverseModuleDescriptor universe_module_core_panic;
extern const UniverseModuleDescriptor universe_module_core_serial;
extern const UniverseModuleDescriptor universe_module_core_interrupts;
extern const UniverseModuleDescriptor universe_module_core_scheduler;
extern const UniverseModuleDescriptor universe_module_core_syscalls;
extern const UniverseModuleDescriptor universe_module_core_smp;
extern const UniverseModuleDescriptor universe_module_core_module_registry;
extern const UniverseModuleDescriptor universe_module_core_clock;
extern const UniverseModuleDescriptor universe_module_memory_physical;
extern const UniverseModuleDescriptor universe_module_memory_virtual;
extern const UniverseModuleDescriptor universe_module_memory_heap;
extern const UniverseModuleDescriptor universe_module_memory_address_space;
extern const UniverseModuleDescriptor universe_module_memory_slab;
extern const UniverseModuleDescriptor universe_module_memory_cache;
extern const UniverseModuleDescriptor universe_module_memory_dma;
extern const UniverseModuleDescriptor universe_module_memory_swap;
extern const UniverseModuleDescriptor universe_module_memory_protection;
extern const UniverseModuleDescriptor universe_module_memory_page_zero;
extern const UniverseModuleDescriptor universe_module_storage_ramfs;
extern const UniverseModuleDescriptor universe_module_storage_block;
extern const UniverseModuleDescriptor universe_module_storage_partition;
extern const UniverseModuleDescriptor universe_module_storage_ata;
extern const UniverseModuleDescriptor universe_module_storage_ahci;
extern const UniverseModuleDescriptor universe_module_storage_nvme;
extern const UniverseModuleDescriptor universe_module_storage_ramdisk;
extern const UniverseModuleDescriptor universe_module_storage_page_cache;
extern const UniverseModuleDescriptor universe_module_storage_flush;
extern const UniverseModuleDescriptor universe_module_storage_health;
extern const UniverseModuleDescriptor universe_module_drivers_ps2;
extern const UniverseModuleDescriptor universe_module_drivers_keyboard;
extern const UniverseModuleDescriptor universe_module_drivers_mouse;
extern const UniverseModuleDescriptor universe_module_drivers_framebuffer;
extern const UniverseModuleDescriptor universe_module_drivers_pit;
extern const UniverseModuleDescriptor universe_module_drivers_pci;
extern const UniverseModuleDescriptor universe_module_drivers_usb_core;
extern const UniverseModuleDescriptor universe_module_drivers_usb_hid;
extern const UniverseModuleDescriptor universe_module_drivers_acpi;
extern const UniverseModuleDescriptor universe_module_drivers_audio;
extern const UniverseModuleDescriptor universe_module_filesystem_path;
extern const UniverseModuleDescriptor universe_module_filesystem_directory;
extern const UniverseModuleDescriptor universe_module_filesystem_file_io;
extern const UniverseModuleDescriptor universe_module_filesystem_mount;
extern const UniverseModuleDescriptor universe_module_filesystem_initramfs;
extern const UniverseModuleDescriptor universe_module_filesystem_devfs;
extern const UniverseModuleDescriptor universe_module_filesystem_procfs;
extern const UniverseModuleDescriptor universe_module_filesystem_fat;
extern const UniverseModuleDescriptor universe_module_filesystem_ext2;
extern const UniverseModuleDescriptor universe_module_filesystem_permissions;
extern const UniverseModuleDescriptor universe_module_network_ethernet;
extern const UniverseModuleDescriptor universe_module_network_arp;
extern const UniverseModuleDescriptor universe_module_network_ipv4;
extern const UniverseModuleDescriptor universe_module_network_ipv6;
extern const UniverseModuleDescriptor universe_module_network_icmp;
extern const UniverseModuleDescriptor universe_module_network_dhcp;
extern const UniverseModuleDescriptor universe_module_network_dns;
extern const UniverseModuleDescriptor universe_module_network_udp;
extern const UniverseModuleDescriptor universe_module_network_tcp;
extern const UniverseModuleDescriptor universe_module_network_sockets;
extern const UniverseModuleDescriptor universe_module_security_boot_verify;
extern const UniverseModuleDescriptor universe_module_security_identity;
extern const UniverseModuleDescriptor universe_module_security_capability;
extern const UniverseModuleDescriptor universe_module_security_keyring;
extern const UniverseModuleDescriptor universe_module_security_crypto;
extern const UniverseModuleDescriptor universe_module_security_random;
extern const UniverseModuleDescriptor universe_module_security_audit;
extern const UniverseModuleDescriptor universe_module_security_aslr;
extern const UniverseModuleDescriptor universe_module_security_syscall_guard;
extern const UniverseModuleDescriptor universe_module_security_isolation;
extern const UniverseModuleDescriptor universe_module_userland_init;
extern const UniverseModuleDescriptor universe_module_userland_shell;
extern const UniverseModuleDescriptor universe_module_userland_libc;
extern const UniverseModuleDescriptor universe_module_userland_runtime;
extern const UniverseModuleDescriptor universe_module_userland_packages;
extern const UniverseModuleDescriptor universe_module_userland_package_index;
extern const UniverseModuleDescriptor universe_module_userland_services;
extern const UniverseModuleDescriptor universe_module_userland_login;
extern const UniverseModuleDescriptor universe_module_userland_settings;
extern const UniverseModuleDescriptor universe_module_userland_diagnostics;
extern const UniverseModuleDescriptor universe_module_graphics_framebuffer;
extern const UniverseModuleDescriptor universe_module_graphics_primitives;
extern const UniverseModuleDescriptor universe_module_graphics_font;
extern const UniverseModuleDescriptor universe_module_graphics_cursor;
extern const UniverseModuleDescriptor universe_module_graphics_window_manager;
extern const UniverseModuleDescriptor universe_module_graphics_compositor;
extern const UniverseModuleDescriptor universe_module_graphics_input_events;
extern const UniverseModuleDescriptor universe_module_graphics_themes;
extern const UniverseModuleDescriptor universe_module_graphics_display_modes;
extern const UniverseModuleDescriptor universe_module_graphics_screenshots;
extern const UniverseModuleDescriptor universe_module_tooling_build;
extern const UniverseModuleDescriptor universe_module_tooling_ci;
extern const UniverseModuleDescriptor universe_module_tooling_emulator;
extern const UniverseModuleDescriptor universe_module_tooling_release;
extern const UniverseModuleDescriptor universe_module_tooling_package_catalog;
extern const UniverseModuleDescriptor universe_module_tooling_metrics;
extern const UniverseModuleDescriptor universe_module_tooling_documentation;
extern const UniverseModuleDescriptor universe_module_tooling_debugger;
extern const UniverseModuleDescriptor universe_module_tooling_tracing;
extern const UniverseModuleDescriptor universe_module_tooling_image_builder;

static const UniverseModuleDescriptor *const catalog_entries[] = {
    &universe_module_core_boot,
    &universe_module_core_cpu,
    &universe_module_core_panic,
    &universe_module_core_serial,
    &universe_module_core_interrupts,
    &universe_module_core_scheduler,
    &universe_module_core_syscalls,
    &universe_module_core_smp,
    &universe_module_core_module_registry,
    &universe_module_core_clock,
    &universe_module_memory_physical,
    &universe_module_memory_virtual,
    &universe_module_memory_heap,
    &universe_module_memory_address_space,
    &universe_module_memory_slab,
    &universe_module_memory_cache,
    &universe_module_memory_dma,
    &universe_module_memory_swap,
    &universe_module_memory_protection,
    &universe_module_memory_page_zero,
    &universe_module_storage_ramfs,
    &universe_module_storage_block,
    &universe_module_storage_partition,
    &universe_module_storage_ata,
    &universe_module_storage_ahci,
    &universe_module_storage_nvme,
    &universe_module_storage_ramdisk,
    &universe_module_storage_page_cache,
    &universe_module_storage_flush,
    &universe_module_storage_health,
    &universe_module_drivers_ps2,
    &universe_module_drivers_keyboard,
    &universe_module_drivers_mouse,
    &universe_module_drivers_framebuffer,
    &universe_module_drivers_pit,
    &universe_module_drivers_pci,
    &universe_module_drivers_usb_core,
    &universe_module_drivers_usb_hid,
    &universe_module_drivers_acpi,
    &universe_module_drivers_audio,
    &universe_module_filesystem_path,
    &universe_module_filesystem_directory,
    &universe_module_filesystem_file_io,
    &universe_module_filesystem_mount,
    &universe_module_filesystem_initramfs,
    &universe_module_filesystem_devfs,
    &universe_module_filesystem_procfs,
    &universe_module_filesystem_fat,
    &universe_module_filesystem_ext2,
    &universe_module_filesystem_permissions,
    &universe_module_network_ethernet,
    &universe_module_network_arp,
    &universe_module_network_ipv4,
    &universe_module_network_ipv6,
    &universe_module_network_icmp,
    &universe_module_network_dhcp,
    &universe_module_network_dns,
    &universe_module_network_udp,
    &universe_module_network_tcp,
    &universe_module_network_sockets,
    &universe_module_security_boot_verify,
    &universe_module_security_identity,
    &universe_module_security_capability,
    &universe_module_security_keyring,
    &universe_module_security_crypto,
    &universe_module_security_random,
    &universe_module_security_audit,
    &universe_module_security_aslr,
    &universe_module_security_syscall_guard,
    &universe_module_security_isolation,
    &universe_module_userland_init,
    &universe_module_userland_shell,
    &universe_module_userland_libc,
    &universe_module_userland_runtime,
    &universe_module_userland_packages,
    &universe_module_userland_package_index,
    &universe_module_userland_services,
    &universe_module_userland_login,
    &universe_module_userland_settings,
    &universe_module_userland_diagnostics,
    &universe_module_graphics_framebuffer,
    &universe_module_graphics_primitives,
    &universe_module_graphics_font,
    &universe_module_graphics_cursor,
    &universe_module_graphics_window_manager,
    &universe_module_graphics_compositor,
    &universe_module_graphics_input_events,
    &universe_module_graphics_themes,
    &universe_module_graphics_display_modes,
    &universe_module_graphics_screenshots,
    &universe_module_tooling_build,
    &universe_module_tooling_ci,
    &universe_module_tooling_emulator,
    &universe_module_tooling_release,
    &universe_module_tooling_package_catalog,
    &universe_module_tooling_metrics,
    &universe_module_tooling_documentation,
    &universe_module_tooling_debugger,
    &universe_module_tooling_tracing,
    &universe_module_tooling_image_builder,
};

const UniverseModuleDescriptor *const *
universe_module_catalog(size_t *count) {
    if (count)
        *count = sizeof(catalog_entries) / sizeof(catalog_entries[0]);
    return catalog_entries;
}
