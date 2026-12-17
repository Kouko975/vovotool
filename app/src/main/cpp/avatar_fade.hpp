#pragma once
// Override only the camera factor while native material data is calculated.
struct AvatarFadeTarget {P object=0,owner=0;};
// Only the game thread that sampled the camera may modify its targets.
thread_local AvatarFadeTarget avatarFadeTargets[2];
std::atomic<bool> avatarFadeEnabled{true};
std::atomic<int> avatarFadeStatus{0},avatarFadeRequested{1000},avatarFadeOutput{1000},avatarFadeCount{0};
std::atomic<unsigned long> avatarFadeCalls{0},avatarFadeOverrides{0},avatarFadeRestores{0};
thread_local bool avatarFadeWasActive=false;
void(*originalAvatarFadeRecalculate)(void*,void*)=nullptr;
bool avatarFadeValue(float value){return std::isfinite(value)&&value>=0&&value<=1;}
bool validAvatarFadeTarget(const AvatarFadeTarget& target){
    return target.object&&classIs(target.object,"OOAOENNDLKH")&&read<P>(target.object+0x28)==target.owner&&classIs(target.owner,"ABNINHDJNFG");
}
void avatarFadeRecalculateHook(void* self,void* method){
    avatarFadeCalls++;
    const P object=(P)self;
    bool override=false;float saved=0;
    if(avatarFadeStatus==1&&object)for(const auto& target:avatarFadeTargets){
        if(target.object!=object||!validAvatarFadeTarget(target))continue;
        saved=read<float>(object+0x18c,-1);
        if(avatarFadeValue(saved)){
            override=avatarFadeEnabled&&saved!=1;
            avatarFadeRequested=static_cast<int>(saved*1000);
            avatarFadeOutput=override?1000:static_cast<int>(saved*1000);
            if(override){write<float>(object+0x18c,1);avatarFadeOverrides++;}
        }
        break;
    }
    originalAvatarFadeRecalculate(self,method);
    if(override)write<float>(object+0x18c,saved);
}
void updateAvatarFade(P address){
    if(avatarFadeStatus!=1)return;
    const P root=read<P>(address+profile::singletonRoot),mgr=read<P>(root+0x9200);
    const P world=classIs(mgr,"IGCKGGHDHKB")?read<P>(mgr+0x48):0;
    const P camera=classIs(world,"FHCMIBMLCDE")?read<P>(world+0x528):0;
    const P binding=classIs(camera,"HHIKNMLNICD")?read<P>(camera+0x5a8):0;
    const bool active=avatarFadeEnabled;
    int count=0;
    for(int i=0;i<2;i++){
        auto& target=avatarFadeTargets[i];
        P object=classIs(binding,"GMAMEKJGNGF")?read<P>(binding+(i?0x70:0x20)):0;
        AvatarFadeTarget current{object,read<P>(object+0x28)};
        if(!validAvatarFadeTarget(current)||current.owner!=read<P>(binding+(i?0x60:0x58))){target={};continue;}
        const bool changed=target.object!=current.object||target.owner!=current.owner;
        target=current;count++;
        if(changed||active!=avatarFadeWasActive){
            avatarFadeRecalculateHook((void*)object,nullptr);
            if(!active)avatarFadeRestores++;
        }
    }
    avatarFadeCount=count;avatarFadeWasActive=active;
}
void installAvatarFade(P address){
    for(const auto& pin:profile::avatarFadePins){unsigned char bytes[16]{};
        if(!readMemory(address+pin.rva,bytes,16)||std::memcmp(bytes,pin.bytes,16)){avatarFadeStatus=-1;return;}}
    if(hookFunction((void*)(address+profile::avatarFadeRecalculate),(void*)avatarFadeRecalculateHook,(void**)&originalAvatarFadeRecalculate)){
        avatarFadeStatus=-2;return;
    }
    avatarFadeStatus=1;
}
