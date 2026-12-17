#pragma once
#include <cstdio>
std::atomic<unsigned> switchFlowLogs{0};
void switchFlowLog(const char* kind,int a,int b,int c){
    if(switchFlowLogs.fetch_add(1)>=1000)return;
    char text[160];std::snprintf(text,sizeof(text),"switchflow t=%lld %s a=%d b=%d c=%d",static_cast<long long>(nowMs()),kind,a,b,c);log(text);
}
std::atomic<bool> avatarSwitchEnabled{false};
std::atomic<int> avatarSwitchStatus{0},avatarSwitchLastFail{0};
std::atomic<unsigned long> avatarSwitchCalls{0},avatarSwitchOverrides{0},avatarSwitchAccepted{0};
std::atomic<int> avatarSwitchMessageFail{-1},avatarSwitchMessageCaller{0},avatarSwitchRetCode{0},avatarSwitchRetCaller{0};
std::atomic<unsigned long> avatarSwitchMessages{0},avatarSwitchRetCalls{0};
std::atomic<int> avatarSwitchTraceMask{0},avatarSwitchTraceReason{0};
std::atomic<unsigned long> avatarSwitchExitCounts[10]{};
std::atomic<int> avatarSwitchToastCaller{0};std::atomic<unsigned long> avatarSwitchToasts{0};

// 7.3 check signature gained an explicit output pointer before the two
// cooldown/state flags. Preserve every register and stack slot verbatim.
using AvatarSwitchCheck=bool(*)(void*,void*,void*,int*,int*,bool,bool,bool,int,int,void*);
AvatarSwitchCheck originalAvatarSwitch=nullptr;
bool avatarSwitchHook(void* entity,void* target,void* data,int* fail,int* contextType,bool p5,bool p6,bool p7,int a9,int a10,void* method){
    avatarSwitchCalls++;
    if(avatarSwitchStatus==1&&avatarSwitchEnabled&&windowFocused&&
       contextPageIs(topUiContext(),u"InLevelMainPage")&&
       classIs((P)entity,gameClasses().entity)&&classIs((P)target,gameClasses().entity)&&
       classIs((P)data,gameClasses().switchData)&&!p6){
        p6=true;avatarSwitchOverrides++;
    }
    bool result=originalAvatarSwitch(entity,target,data,fail,contextType,p5,p6,p7,a9,a10,method);
    avatarSwitchLastFail=fail?read<int>((P)fail,-1):-1;
    if(result)avatarSwitchAccepted++;
    return result;
}
using AvatarSwitchRequest=bool(*)(void*,uint64_t,uint32_t,bool,bool,bool,bool,bool,bool,void*);
AvatarSwitchRequest originalAvatarSwitchRequest=nullptr;
std::atomic<unsigned long> avatarSwitchRequests{0},avatarSwitchSent{0};
bool avatarSwitchRequestHook(void* self,uint64_t guid,uint32_t id,bool a,bool b,bool c,bool d,bool e,bool f,void* method){
    avatarSwitchRequests++;
    const bool bypass=avatarSwitchStatus==1&&avatarSwitchEnabled&&windowFocused&&classIs((P)self,gameClasses().player)&&contextPageIs(topUiContext(),u"InLevelMainPage");
    float saved=read<float>((P)self+offsets().switchTimer);
    if(bypass){
        write<float>((P)self+offsets().switchTimer,-1000000.f);
        // The seventh explicit flag feeds both the nested change-cooldown check
        // and the native request's ignore-cooldown boolean.
        e=true;
    }
    bool result=originalAvatarSwitchRequest(self,guid,id,a,b,c,d,e,f,method);
    if(bypass)write<float>((P)self+offsets().switchTimer,saved);
    if(result)avatarSwitchSent++;
    return result;
}
float(*originalSwitchCooldown)(void*,void*)=nullptr;
std::atomic<unsigned> switchCooldownLogs{0};
float switchCooldownTrace(void* self,void* method){
    float value=originalSwitchCooldown(self,method);
    bool zero=avatarSwitchStatus==1&&avatarSwitchEnabled&&windowFocused&&
        classIs((P)self,gameClasses().player)&&contextPageIs(topUiContext(),u"InLevelMainPage");
    if(value>0&&switchCooldownLogs.fetch_add(1)<24)switchFlowLog("cooldown",static_cast<int>(value),zero,static_cast<int>((P)__builtin_return_address(0)-base.load()));
    return zero?0.f:value;
}
bool(*originalAvatarSwitchReady)(void*,void*)=nullptr;
bool avatarSwitchReadyHook(void* self,void* method){
    if(avatarSwitchStatus==1&&avatarSwitchEnabled&&windowFocused&&classIs((P)self,gameClasses().player)&&contextPageIs(topUiContext(),u"InLevelMainPage"))return true;
    return originalAvatarSwitchReady(self,method);
}
void installAvatarSwitch(P address){
    for(const auto& pin:profile::active->avatarSwitchPins){unsigned char bytes[16]{};
        if(!readMemory(address+pin.rva,bytes,16)||std::memcmp(bytes,pin.bytes,16)){avatarSwitchStatus=-1;return;}}
    if(hookFunction((void*)(address+profile::active->avatarSwitchCheck),(void*)avatarSwitchHook,(void**)&originalAvatarSwitch)||
       hookFunction((void*)(address+profile::active->avatarSwitchRequest),(void*)avatarSwitchRequestHook,(void**)&originalAvatarSwitchRequest)||
       hookFunction((void*)(address+profile::active->avatarSwitchReady),(void*)avatarSwitchReadyHook,(void**)&originalAvatarSwitchReady)||
       hookFunction((void*)(address+profile::active->switchTraceCooldown),(void*)switchCooldownTrace,(void**)&originalSwitchCooldown)){
        avatarSwitchStatus=-2;return;
    }
    avatarSwitchStatus=1;
    log("Avatar switch hooks installed (check/request/ready/cooldown)");
}
