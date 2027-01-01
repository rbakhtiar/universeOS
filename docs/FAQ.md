# Frequently Asked Questions

## Is UniverseOS production-ready?
No. It is an early-stage x86-64 operating-system prototype.

## Does it boot?
The repository builds a Limine-bootable ISO, and CI boots it in QEMU q35 and checks selected kernel self-tests and a serial boot marker.

## Does it run on physical laptops?
No physical laptop model is currently qualified by the project. Hardware-specific testing is required.

## Does it have a persistent filesystem?
Not yet. The Files app uses demo RAM files and Notepad notes are RAM-backed.

## Does it support USB or networking?
The project does not currently claim complete USB or networking support.

## Does it support user-mode applications and system calls?
A complete user-mode process environment and stable syscall ABI are not yet implemented.

## How do I build it?
Follow BUILDING.md or the build instructions in the root README.

## How can I contribute?
Read the root CONTRIBUTING.md and open an issue or pull request with a clear description and test evidence.
