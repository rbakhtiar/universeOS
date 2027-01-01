#include "../kernel/storage/block_device.hpp"
#include <cstdio>
#include <cstring>
namespace {
constexpr uint32_t S=512, N=8;
uint8_t disk[S*N]; unsigned failures=0, flushes=0;
void check(bool ok,const char* label){std::printf("[%s] %s\n",ok?"PASS":"FAIL",label);if(!ok)++failures;}
bool rd(void* c,uint64_t l,uint32_t n,void* b){std::memcpy(b,static_cast<uint8_t*>(c)+l*S,n*S);return true;}
bool wr(void* c,uint64_t l,uint32_t n,void* b){std::memcpy(static_cast<uint8_t*>(c)+l*S,b,n*S);return true;}
bool fl(void*){++flushes;return true;}
}
int main(){
 Storage::BlockDevice d{disk,N,S,false,rd,wr,fl};
 uint8_t in[S]={},out[S]={}; in[0]=0xA5;in[S-1]=0x5A;
 check(Storage::write(&d,2,1,in,sizeof in)==Storage::BlockError::Ok,"sector write");
 check(Storage::read(&d,2,1,out,sizeof out)==Storage::BlockError::Ok,"sector read");
 check(std::memcmp(in,out,S)==0,"readback matches written bytes");
 check(Storage::flush(&d)==Storage::BlockError::Ok&&flushes==1,"flush callback");
 check(Storage::read(&d,N,1,out,S)==Storage::BlockError::OutOfRange,"end LBA rejected");
 check(Storage::read(&d,N-1,2,out,S)==Storage::BlockError::OutOfRange,"cross-boundary transfer rejected");
 check(Storage::read(&d,0,0,out,S)==Storage::BlockError::InvalidArgument,"zero count rejected");
 check(Storage::read(&d,0,1,nullptr,S)==Storage::BlockError::InvalidArgument,"null buffer rejected");
 check(Storage::read(&d,0,1,out,S-1)==Storage::BlockError::BufferTooSmall,"short buffer rejected");
 d.read_only=true;
 check(Storage::write(&d,0,1,in,S)==Storage::BlockError::ReadOnly,"read-only write rejected");
 Storage::BlockDevice bad=d;bad.sector_size=1000;
 check(Storage::read(&bad,0,1,out,S)==Storage::BlockError::InvalidDevice,"bad geometry rejected");
 Storage::BlockDevice noflush=d;noflush.flush=nullptr;
 check(Storage::flush(&noflush)==Storage::BlockError::Unsupported,"missing flush reported");
 std::printf("Storage block API tests: %u failure(s)\n",failures);return failures?1:0;
}
