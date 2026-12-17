#include <atomic>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cstdio>
using P=uintptr_t;
unsigned char memory[0x40000]{};
template<class T>T read(P p,T fallback={}){if(p+sizeof(T)>sizeof(memory))return fallback;T v;std::memcpy(&v,memory+p,sizeof(v));return v;}
template<class T>void write(P p,T v){assert(p+sizeof(T)<=sizeof(memory));std::memcpy(memory+p,&v,sizeof(v));}
bool readMemory(P p,void* v,size_t n){if(p+n>sizeof(memory))return false;std::memcpy(v,memory+p,n);return true;}
int(*hookFunction)(void*,void*,void**)=nullptr;
#include "profile.hpp"
#include "fog.hpp"
static int copyCalls;
void fakeCopy(void* destination,void* source,void*){
    copyCalls++;
    if(!destination)return;
    write<uint8_t>((P)destination+0x40,read<uint8_t>((P)source+0x40));
    write<uint32_t>((P)destination+0x44,read<uint32_t>((P)source+0x44));
}
int main(){
    auto mock=profile::cn;profile::active=&mock;
    fogStatus=1;originalFogCopy=fakeCopy;
    write<uint8_t>(0x1040,1);write<uint32_t>(0x1044,4);
    fogDisabled=false;fogCopyHook((void*)0x2000,(void*)0x1000,nullptr);
    assert(copyCalls==1&&read<uint8_t>(0x2040)==1&&read<uint32_t>(0x2044)==4&&fogCleared==0);
    fogDisabled=true;write<uint8_t>(0x2040,1);
    fogCopyHook((void*)0x2000,(void*)0x1000,nullptr);
    assert(copyCalls==2&&read<uint8_t>(0x2040)==0&&read<uint8_t>(0x1040)==1&&read<uint32_t>(0x2044)==4&&fogCleared==1);
    write<uint8_t>(0x2040,1);fogCopyHook((void*)0x2000,(void*)0x1000,nullptr);
    assert(read<uint8_t>(0x2040)==0&&fogCleared==2);
    fogStatus=-1;write<uint8_t>(0x2040,1);fogCopyHook((void*)0x2000,(void*)0x1000,nullptr);
    assert(read<uint8_t>(0x2040)==1&&fogCleared==2);
    profile::active=&profile::global;fogStatus=0;installFog(0x1000);assert(fogStatus==-1);
    puts("PASS: fog copy clears only the destination enable byte when enabled, preserving source and mode");
}
