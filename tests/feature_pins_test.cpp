// Exercise production installation against a sparse, non-executable fake library.
#include <cassert>
#include <cstdio>
#include <sys/mman.h>
#include "module.cpp"

static P image,failAt;
static bool tickInstalled;
static int fakeHook(void* where,void*,void**){
    if((P)where==failAt)return -1;
    if((P)where==image+profile::tick)tickInstalled=true;
    return 0;
}
template<size_t N> void seed(const profile::Pin (&pins)[N]){
    for(const auto& pin:pins)std::memcpy((void*)(image+pin.rva),pin.bytes,sizeof(pin.bytes));
}
void simulate(P mismatch,P failure=0){
    base=0;tickInstalled=false;failAt=image+failure;menuTapProbe={};
    if(mismatch)*(unsigned char*)(image+mismatch)^=1;
    install(image);
    if(mismatch)*(unsigned char*)(image+mismatch)^=1;
}
int main(){
    constexpr size_t size=profile::singletonRoot+0x1000;
    image=(P)mmap(nullptr,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(image!=(P)MAP_FAILED);
    hookFunction=fakeHook;
    seed(profile::corePins);seed(profile::craftPins);seed(profile::expeditionPins);seed(profile::dailyPins);
    seed(profile::mapMousePins);seed(profile::menuMousePins);seed(profile::menuTapPins);seed(profile::uidPins);
    simulate(0);
    assert(tickInstalled&&stage==1&&craftVerified&&dailyVerified&&expeditionVerified&&menuTapProbe.pickUi);
    for(P rva:{profile::transformParent,profile::componentGameObject}){
        simulate(rva);
        assert(tickInstalled&&menuDragReady&&!menuTapProbe.pickUi&&uidStatus==-1);
    }
    simulate(profile::uidTextSetter);
    assert(tickInstalled&&menuTapProbe.pickUi&&uidStatus==-1);
    simulate(profile::stringFromUtf16);
    assert(tickInstalled&&!craftVerified&&dailyVerified&&expeditionVerified&&uidStatus==-1);
    simulate(profile::dailyRewardTaken);
    assert(tickInstalled&&craftVerified&&!dailyVerified&&expeditionVerified);
    simulate(profile::openExpedition);
    assert(tickInstalled&&craftVerified&&dailyVerified&&!expeditionVerified);
    enabled=true;windowFocused=true;stage=2;expeditionEnabled=true;
    assert(!Java_com_qi_vovotool_NativeBridge_expeditionKey(nullptr,nullptr,true));
    assert(!expeditionPending);
    simulate(profile::tick);
    assert(!tickInstalled&&stage==-1);
    for(P rva:{profile::tick,profile::keyboardUpdate}){
        simulate(0,rva);
        assert(!tickInstalled&&stage==-2);
    }
    munmap((void*)image,size);
    puts("PASS: shared dependencies, isolated optional failures and core failure reporting");
}
