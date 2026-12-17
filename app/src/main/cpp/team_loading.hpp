#pragma once
// Resume the existing team-page coroutine after the main page is ready.
// Its initialization and native eligibility checks remain in the original.
std::atomic<bool> teamLoadingEnabled{false};
std::atomic<int> teamLoadingStatus{0},teamLoadingDuration{0},teamLoadingElapsed{0};
std::atomic<unsigned long> teamLoadingCalls{0},teamLoadingSkipped{0},teamLoadingWaiting{0};
bool(*originalTeamLoading)(void*,void*)=nullptr;
bool teamLoadingHook(void* iterator,void* method){
    teamLoadingCalls++;
    P owner=0;float saved=0;bool shorten=false;
    if(teamLoadingStatus==1&&teamLoadingEnabled&&windowFocused&&
       classIs((P)iterator,gameClasses().teamIterator)&&read<int>((P)iterator+offsets().teamStep)==1){
        owner=read<P>((P)iterator+offsets().teamOwner);
        if(classIs(owner,gameClasses().mainPage)&&owner==topUiContext()&&contextPageIs(owner,u"InLevelMainPage")){
            float elapsed=read<float>(owner+offsets().teamElapsed,-1);saved=read<float>(owner+offsets().teamDuration,-1);
            const bool valid=std::isfinite(saved)&&saved>=0&&saved<=60&&std::isfinite(elapsed)&&elapsed>=0&&elapsed<=120;
            if(valid){teamLoadingDuration=static_cast<int>(saved*1000);teamLoadingElapsed=static_cast<int>(elapsed*1000);}
            shorten=valid&&read<int>(owner+offsets().pageActive,-1)==0&&read<int>(owner+offsets().pageLoaded,-1)==3;
            if(shorten){write<float>(owner+offsets().teamDuration,0);teamLoadingSkipped++;}
            else teamLoadingWaiting++;
        }
    }
    bool result=originalTeamLoading(iterator,method);
    if(shorten)write<float>(owner+offsets().teamDuration,saved);
    return result;
}
void installTeamLoading(P address){
    for(const auto& pin:profile::active->teamLoadingPins){unsigned char bytes[16]{};
        if(!readMemory(address+pin.rva,bytes,16)||std::memcmp(bytes,pin.bytes,16)){teamLoadingStatus=-1;return;}}
    if(hookFunction((void*)(address+profile::active->teamLoadingMoveNext),(void*)teamLoadingHook,(void**)&originalTeamLoading)){
        teamLoadingStatus=-2;return;
    }
    teamLoadingStatus=1;
}
