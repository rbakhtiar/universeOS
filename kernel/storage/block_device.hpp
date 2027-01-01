#pragma once
#include <stddef.h>
#include <stdint.h>
namespace Storage {
enum class BlockError : uint8_t { Ok, InvalidDevice, InvalidArgument, OutOfRange, BufferTooSmall, ReadOnly, Unsupported, IoFailure };
using TransferFn = bool (*)(void*, uint64_t, uint32_t, void*);
using FlushFn = bool (*)(void*);
struct BlockDevice {
    void* context;
    uint64_t sector_count;
    uint32_t sector_size;
    bool read_only;
    TransferFn read;
    TransferFn write;
    FlushFn flush;
};
inline bool valid_geometry(const BlockDevice& d) {
    return d.sector_count && d.sector_size >= 512 && d.sector_size <= 4096 &&
           (d.sector_size & (d.sector_size - 1)) == 0;
}
inline BlockError validate_transfer(const BlockDevice* d, uint64_t lba,
                                    uint32_t count, const void* buffer,
                                    size_t bytes) {
    if (!d || !valid_geometry(*d)) return BlockError::InvalidDevice;
    if (!buffer || !count) return BlockError::InvalidArgument;
    if (lba >= d->sector_count || uint64_t(count) > d->sector_count - lba)
        return BlockError::OutOfRange;
    if (size_t(count) > SIZE_MAX / size_t(d->sector_size))
        return BlockError::InvalidArgument;
    if (bytes < size_t(count) * size_t(d->sector_size))
        return BlockError::BufferTooSmall;
    return BlockError::Ok;
}
inline BlockError read(BlockDevice* d, uint64_t lba, uint32_t count,
                       void* buffer, size_t bytes) {
    auto e=validate_transfer(d,lba,count,buffer,bytes);
    if(e!=BlockError::Ok) return e;
    if(!d->read) return BlockError::Unsupported;
    return d->read(d->context,lba,count,buffer)?BlockError::Ok:BlockError::IoFailure;
}
inline BlockError write(BlockDevice* d, uint64_t lba, uint32_t count,
                        const void* buffer, size_t bytes) {
    auto e=validate_transfer(d,lba,count,buffer,bytes);
    if(e!=BlockError::Ok) return e;
    if(d->read_only) return BlockError::ReadOnly;
    if(!d->write) return BlockError::Unsupported;
    return d->write(d->context,lba,count,const_cast<void*>(buffer))
        ?BlockError::Ok:BlockError::IoFailure;
}
inline BlockError flush(BlockDevice* d) {
    if(!d || !valid_geometry(*d)) return BlockError::InvalidDevice;
    if(!d->flush) return BlockError::Unsupported;
    return d->flush(d->context)?BlockError::Ok:BlockError::IoFailure;
}
}
