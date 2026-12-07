
#![no_std]

/// Align an address upwards to the next alignment boundary.
#[no_mangle]
pub extern "C" fn universe_rust_align_up(
    value: usize,
    alignment: usize,
) -> usize {
    if alignment == 0 || !alignment.is_power_of_two() {
        return 0;
    }

    value
        .checked_add(alignment - 1)
        .map(|v| v & !(alignment - 1))
        .unwrap_or(0)
}

/// Check whether an address is correctly aligned.
#[no_mangle]
pub extern "C" fn universe_rust_is_aligned(
    address: usize,
    alignment: usize,
) -> bool {
    alignment != 0
        && alignment.is_power_of_two()
        && address & (alignment - 1) == 0
}

/// Calculate the number of pages required.
#[no_mangle]
pub extern "C" fn universe_rust_pages_required(
    bytes: usize,
) -> usize {
    const PAGE_SIZE: usize = 4096;

    if bytes == 0 {
        return 0;
    }

    bytes
        .checked_add(PAGE_SIZE - 1)
        .map(|v| v / PAGE_SIZE)
        .unwrap_or(0)
}

/// Kernel version identifier.
#[no_mangle]
pub extern "C" fn universe_rust_version() -> u32 {
    0x00000200
}
