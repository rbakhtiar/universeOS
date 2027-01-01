# Release Process

This document describes a cautious release workflow for the current UniverseOS prototype.

## 1. Prepare

- Start from the intended commit on the default branch.
- Review the README, roadmap, changelog, and development-status page.
- Confirm that documented features and compatibility claims match the source and tests.
- Do not describe a QEMU-tested build as qualified for physical laptops.

## 2. Build and verify

On a supported Debian/Ubuntu x86-64 build host, install the dependencies listed in the README and prepare the matching Limine binary files.

Run:

```sh
make clean
make
ruby tools/release/test_release.rb
```

For the release wrapper, run:

```sh
bash scripts/build.sh
```

The wrapper performs dependency checks, builds/packages the ISO, generates a SHA-256 manifest, and verifies artifact integrity. The documented output is placed in `dist/`.

## 3. Test

- Confirm the kernel is ELF64 x86-64 and the ISO boot catalog checks pass.
- Boot the ISO in QEMU q35 and inspect serial output.
- Confirm the expected self-test markers and `UNIVERSEOS_BOOT_OK`.
- Run the release-manifest regression tests.
- Manually inspect desktop and input behaviour; the CI smoke test does not cover all interactive behaviour.
- Record the exact commit, tool versions, QEMU version, machine type, guest RAM, and test results.

## 4. Publish

For each published build:

- Use a clear version tag and release title.
- Attach the exact ISO produced by the tested commit.
- Publish the matching SHA-256 manifest.
- Include concise release notes, known issues, and test configuration.
- Keep source and license notices available with the release.
- Do not replace an artifact after publishing without issuing a clearly identified corrected release.

## 5. After release

Record bugs and regression results. If an artifact is rebuilt, regenerate its checksum and rerun the relevant verification. A checksum confirms file integrity against the published digest; it does not prove that the software is safe or bug-free.

## Release boundary

UniverseOS remains an early-stage prototype. A successful build, manifest check, or QEMU boot does not establish production readiness, security, or physical-device compatibility.
