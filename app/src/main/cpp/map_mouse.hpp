#pragma once
// Android EasyTouch uses real touches even in PC UI. Let its existing
// GetMouseTouch feed native map and model gestures on the supported pages.
std::atomic<int> mapMouseStatus{0};
std::atomic<unsigned long> mapMouseFrames{0},mapMouseConverted{0},mapMouseDowns{0},mapMouseUps{0},mapRealTouchFrames{0};
void(*originalMapTouches)(void*,bool,int,void*)=nullptr;
bool(*mapMouseHeld)(int)=nullptr;
bool(*mapMouseDown)(int)=nullptr;
bool(*mapMouseUp)(int)=nullptr;
void forwardMouseSample(void* self,void* method){
    const auto remote=read<uint8_t>((P)self+offsets().easyTouchRemote);
    // enableRemote would otherwise force the real-touch branch again.
    write<uint8_t>((P)self+offsets().easyTouchRemote,0);
    originalMapTouches(self,false,1,method);
    write<uint8_t>((P)self+offsets().easyTouchRemote,remote);
}
#include "menu_mouse_drag.hpp"
void mapTouchesHook(void* self,bool realTouch,int count,void* method){
    P page=0;
    bool map=false;
    if(mapMouseStatus==1&&enabled&&applied&&windowFocused&&realTouch&&!captured&&cursor==1000&&
       read<int>(input+offsets().inputMode)==2&&read<P>(input+offsets().inputTouch)==(P)self&&classIs((P)self,"EasyTouch")){
        const P top=topUiContext();
        const P component=top?read<P>(top+offsets().pageComponent):0;
        if(component&&!classIs(component,"MonoInLevelMainPage")){
            // The known map page can also forward taps without the drag-only pins.
            map=classIs(component,"MonoInLevelMapPage");
            if(map||(menuDragReady&&menuOwnsCursor((void*)top,nullptr)))page=top;
        }
    }
    bool down=false,held=false,up=false;
    if(page){
        down=mapMouseDown(0);held=mapMouseHeld(0);up=mapMouseUp(0);
        if(map){
            mapMouseFrames++;if(count>0)mapRealTouchFrames++;
            if(down)mapMouseDowns++;if(up)mapMouseUps++;
        }
    }
    if(page&&count==0&&nowMs()>=touchLookUntil){
        if(useMenuMouse(self,page,map,down,held,up,method)){
            if(map)mapMouseConverted++;
            return;
        }
    }else clearMenuMouse((P)self);
    originalMapTouches(self,realTouch,count,method);
}
void installMapMouse(P address){
    for(const auto& pin:profile::active->mapMousePins){unsigned char bytes[16]{};
        if(!readMemory(address+pin.rva,bytes,16)||std::memcmp(bytes,pin.bytes,16)){mapMouseStatus=-1;return;}}
    mapMouseHeld=(decltype(mapMouseHeld))(address+profile::active->mapMouseHeld);
    mapMouseDown=(decltype(mapMouseDown))(address+profile::active->mapMouseDown);
    mapMouseUp=(decltype(mapMouseUp))(address+profile::active->mapMouseUp);
    if(hookFunction((void*)(address+profile::active->mapUpdateTouches),(void*)mapTouchesHook,(void**)&originalMapTouches)){
        mapMouseStatus=-2;return;
    }
    installMenuMouseDrag(address);
    if(menuDragReady)installMenuMouseTap(address);
    mapMouseStatus=1;
}
