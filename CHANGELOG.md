# Changelog

Notable repository changes are recorded here. This is an early-stage prototype; entries are not production-readiness claims.

## Unreleased
- Added the first storage-code milestone: a checked block-device API and host-side boundary/error tests. No hardware driver or persistent filesystem is connected yet.
- Expanded the roadmap with staged persistent storage, USB, desktop, scheduler, user-mode, interrupt-routing, and SMP milestones.
- Added a USB architecture and validation plan; USB controller support, HID input, and USB storage remain planned.
- Clarified implementation and verification status for the newly listed milestones.
- Expanded project documentation for architecture, boot, kernel subsystems, building, testing, debugging, and hardware evaluation.
- Added governance and contributor conduct guidance.

## Releases
No versioned release has been declared here yet. Add dated entries when a release is published.


- Added initial x86-64 PCI function enumeration and VirtIO block device-ID discovery, with host-side classification tests (`make pci-test`). No disk I/O driver is included yet.

- Configured CI to attach a disposable VirtIO block disk in QEMU and check PCI discovery.

- Refreshed UniverseOS desktop typography, wallpaper accents, system bar, dock styling and window title bar.


## [Unreleased] - 2027-01-01

### Changed
- Added dedicated lowercase bitmap glyphs and additional punctuation to improve desktop text readability.
- Updated interface labels to sentence case and enlarged window-title typography.
- Refined the home screen with a framed welcome panel, accent rails, and separated app rows.
