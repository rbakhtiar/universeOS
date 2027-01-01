# Filesystem

## Current status
The Files app currently displays demo files held in RAM. Notepad notes are also RAM-backed. These are volatile prototype features, not a persistent on-disk filesystem.

Data may be lost on restart. The current UI does not establish support for a physical disk, partition format, FAT, ext4, NTFS, or another persistent filesystem.

## Future work
A persistent filesystem stage needs block-device interfaces, storage drivers, partition handling, metadata validation, error handling, and tests for create/read/write/delete behaviour. Recovery and corruption testing should be considered before real data is stored.
