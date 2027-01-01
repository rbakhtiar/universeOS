# Debugging

## Serial output
UniverseOS writes kernel diagnostics to COM1. Run QEMU with -serial stdio to view messages in the terminal.

## Boot marker
A successful initialization prints UNIVERSEOS_BOOT_OK. CI uses this marker, but its presence does not prove every device or desktop interaction works.

## Troubleshooting
1. Record the exact command and complete error output.
2. Confirm compiler, NASM, Rust target, Limine binary tools, and QEMU are installed.
3. Run make clean && make.
4. Check serial output for the first failing initialization stage.
5. Reproduce with the same QEMU machine and memory settings.
6. File an issue with logs, reproduction steps, expected and actual behaviour.

Do not publish secrets, private keys, or sensitive personal data in bug reports.
