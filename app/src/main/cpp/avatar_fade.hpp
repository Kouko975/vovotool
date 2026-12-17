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
    return target.object&&classIs(target.object,gameClasses().fade)&&read<P>(target.object+offsets().fadeOwner)==target.owner&&classIs(target.owner,gameClasses().entity);
}
void avatarFadeRecalculateHook(void* self,void* method){
    avatarFadeCalls++;
    const P object=(P)self;
    bool override=false;float saved=0;
    if(avatarFadeStatus==1&&object)for(const auto& target:avatarFadeTargets){
        if(target.object!=object||!validAvatarFadeTarget(target))continue;
        saved=read<float>(object+offsets().fadeFactor,-1);
        if(avatarFadeValue(saved)){
            override=avatarFadeEnabled&&saved!=1;
            avatarFadeRequested=static_cast<int>(saved*1000);
            avatarFadeOutput=override?1000:static_cast<int>(saved*1000);
            if(override){write<float>(object+offsets().fadeFactor,1);avatarFadeOverrides++;}
        }
        break;
    }
    originalAvatarFadeRecalculate(self,method);
    if(override)write<float>(object+offsets().fadeFactor,saved);
}
void updateAvatarFade(P address){
    if(avatarFadeStatus!=1)return;
    const P root=read<P>(address+profile::active->singletonRoot),mgr=read<P>(root+offsets().rootCamera);
    const P world=classIs(mgr,gameClasses().cameraManager)?read<P>(mgr+offsets().cameraWorld):0;
    const P camera=classIs(world,gameClasses().world)?read<P>(world+offsets().worldCamera):0;
    const P binding=classIs(camera,gameClasses().camera)?read<P>(camera+offsets().cameraBinding):0;
    const bool active=avatarFadeEnabled;
    int count=0;
    for(int i=0;i<2;i++){
        auto& target=avatarFadeTargets[i];
        P object=classIs(binding,gameClasses().fadeBinding)?read<P>(binding+(i?offsets().fadeComponentB:offsets().fadeComponentA)):0;
        AvatarFadeTarget current{object,read<P>(object+offsets().fadeOwner)};
        if(!validAvatarFadeTarget(current)||current.owner!=read<P>(binding+(i?offsets().fadeOwnerB:offsets().fadeOwnerA))){target={};continue;}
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
    for(const auto& pin:profile::active->avatarFadePins){unsigned char bytes[16]{};
        if(!readMemory(address+pin.rva,bytes,16)||std::memcmp(bytes,pin.bytes,16)){avatarFadeStatus=-1;return;}}
    if(hookFunction((void*)(address+profile::active->avatarFadeRecalculate),(void*)avatarFadeRecalculateHook,(void**)&originalAvatarFadeRecalculate)){
        avatarFadeStatus=-2;return;
    }
    avatarFadeStatus=1;
}
