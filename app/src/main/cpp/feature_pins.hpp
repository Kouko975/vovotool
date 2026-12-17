#pragma once
// An optional dispatcher may move without changing the input or Tick methods.
std::atomic<bool> craftVerified{false},dailyVerified{false},expeditionVerified{false};
template<size_t N>
bool pinsMatch(P address,const profile::Pin (&pins)[N]){
    for(const auto& pin:pins){
        unsigned char bytes[sizeof(pin.bytes)]{};
        if(!readMemory(address+pin.rva,bytes,sizeof(bytes))||
           std::memcmp(bytes,pin.bytes,sizeof(bytes))!=0)return false;
    }
    return true;
}
