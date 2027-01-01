# Contributing to UniverseOS

Thank you for your interest in contributing to UniverseOS.

UniverseOS is an early-stage x86-64 operating-system prototype. Contributions are welcome, but please read these guidelines before opening an issue or pull request.

## Before you start

- Read the project [README](README.md) to understand the current implementation and limitations.
- Check existing GitHub issues and pull requests to avoid duplicate work.
- For large changes, open an issue first to discuss the design and scope.
- Keep changes focused. Small, reviewable pull requests are easier to test.

## Reporting bugs

When opening a bug report, include as much of the following as you can:

- A clear description of the problem.
- Steps to reproduce it.
- The expected result and the actual result.
- Your host operating system and toolchain versions.
- Whether you tested in QEMU or on physical hardware.
- Relevant serial output, logs, screenshots, or error messages.

Do not include passwords, private keys, personal data, or other secrets in reports.

## Suggesting features

Explain the problem the feature would solve, the intended behavior, and any hardware or architecture assumptions. Features that depend on a particular device should identify the device and available technical documentation.

## Making code changes

1. Fork the repository and create a branch for your change.
2. Make the smallest coherent change that addresses the issue.
3. Follow the existing code style and avoid unrelated formatting changes.
4. Add or update tests where practical.
5. Build and run the relevant checks before submitting.
6. Update documentation when behavior, build steps, or compatibility claims change.

For the current build and verification commands, follow the README. Do not describe a feature as supported unless it has been implemented and tested. Clearly distinguish QEMU results from physical-hardware testing.

## Pull requests

A useful pull request should include:

- A concise summary of what changed and why.
- The related issue, if one exists.
- Tests and commands you ran, with their results.
- Any known limitations or follow-up work.

A maintainer may request changes, ask questions, or decline a contribution. Opening a pull request does not guarantee that it will be merged.

## Licensing

UniverseOS is currently published under the GNU General Public License version 3.0 only (GPL-3.0-only). By submitting a contribution, you agree that your contribution will be made available under that license, provided you have the right to do so.

Do not submit code, assets, or documentation copied from another project unless the license permits the intended use and you preserve required notices. Identify third-party material and its license in your pull request.

## Questions

For project questions, use GitHub Issues or Discussions when available.
