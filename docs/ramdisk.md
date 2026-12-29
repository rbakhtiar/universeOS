# RAM-disk block driver

`universe_ramdisk_register` registers caller-supplied memory as a whole-sector
block device through the generic block registry. It supports writable or
read-only mode and returns the block-device ID used by the normal block API.
The backing memory must remain mapped and owned by the caller until
`universe_ramdisk_unregister` succeeds. The block registry must first be
initialized by its module runtime or `universe_block_init()`.

Registration validates non-null backing memory, a non-zero size exactly
divisible by the sector size, supported power-of-two sector sizes (512–4096),
a non-overflowing virtual memory range, and a valid read-only flag. The driver
supports four simultaneous registrations. It does not allocate or reserve
backing memory itself and has no internal locking.

Run `make test-ramdisk` for the mock host tests. The RAM disk is volatile and
is not automatically registered during boot.
