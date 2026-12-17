#pragma once
#include <atomic>
// Clear the EnviroFogSettings enable byte after every native settings copy,
// mirroring the desktop DisplayFog override without altering the source object.
std::atomic<bool> fogDisabled{false};
std::atomic<int> fogStatus{0};
std::atomic<unsigned long> fogCalls{0},fogCleared{0};
void(*originalFogCopy)(void*,void*,void*)=nullptr;
void fogCopyHook(void* destination,void* source,void* method){
    fogCalls++;
    originalFogCopy(destination,source,method);
    if(fogStatus==1&&fogDisabled&&destination){write<uint8_t>((P)destination+0x40,0);fogCleared++;}
}
void installFog(P address){
    if(!profile::active->fogCopy){fogStatus=-1;return;}
    for(const auto& pin:profile::active->fogPins){unsigned char bytes[16]{};
        if(!readMemory(address+pin.rva,bytes,16)||std::memcmp(bytes,pin.bytes,16)){fogStatus=-1;return;}}
    if(hookFunction((void*)(address+profile::active->fogCopy),(void*)fogCopyHook,(void**)&originalFogCopy)){
        fogStatus=-2;return;
    }
    fogStatus=1;
}
