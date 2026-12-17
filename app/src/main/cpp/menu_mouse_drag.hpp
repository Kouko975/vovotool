#pragma once
#include <cmath>

// The map and unclaimed menu targets sample from Down. Regular UI press
// targets wait for a drag so their normal clicks don't get duplicated.
struct MenuMousePoint { float x,y; };
struct MenuMousePosition { float x,y,z; };
#include "menu_mouse_tap.hpp"
struct MenuMouseSession {
    P page=0,easyTouch=0,finger=0;
    MenuMousePoint press{};
    bool allowTap=false;
};
MenuMouseSession menuMouse;
std::atomic<bool> menuDragReady{false};
bool(*menuOwnsCursor)(void*,void*)=nullptr;
MenuMousePosition(*menuMousePosition)(void*)=nullptr;
void(*menuFingerStart)(void*,int,void*)=nullptr;

constexpr int phaseBegan=0,phaseMoved=1,phaseCanceled=4,gestureDrag=1,gestureSwipe=2;

P menuFingerSlot(P easyTouch){
    const P array=read<P>(easyTouch+offsets().easyTouchFingers);
    return classIs(array,"Finger[]")&&read<int>(array+offsets().arrayLength)==100?array+offsets().arrayData:0;
}
void clearMenuMouse(P easyTouch){
    if(menuMouse.easyTouch==easyTouch&&menuMouse.finger){
        const P slot=menuFingerSlot(easyTouch);
        if(slot&&read<P>(slot)==menuMouse.finger)write<P>(slot,0);
    }
    menuMouse={};
}
bool exceedsDragTolerance(MenuMousePoint delta,float tolerance){
    const float distance=delta.x*delta.x+delta.y*delta.y;
    return std::isfinite(distance)&&std::isfinite(tolerance)&&tolerance>=0&&distance>tolerance*tolerance;
}
bool useMenuMouse(void* self,P page,bool mapTap,bool down,bool held,bool up,void* method){
    const P easyTouch=(P)self;
    if(down){
        clearMenuMouse(easyTouch);
        if(mapTap)menuMouse={page,easyTouch,0,{},true};
        else{
            const auto pos=menuMousePosition(nullptr);
            if(!std::isfinite(pos.x)||!std::isfinite(pos.y))return false;
            const MenuMousePoint press{pos.x,pos.y};
            const bool allowTap=menuTapIsUnclaimed(self,press);
            if(allowTap||(held&&!up))menuMouse={page,easyTouch,0,press,allowTap};
            if(!allowTap)return false;
        }
    }
    if(menuMouse.page!=page||menuMouse.easyTouch!=easyTouch||!(down||held||up)){
        clearMenuMouse(easyTouch);return false;
    }

    const bool allowTap=menuMouse.allowTap;
    const bool seedDrag=!allowTap&&!menuMouse.finger;
    float tolerance=0;
    if(seedDrag){
        if(!held){clearMenuMouse(easyTouch);return false;}
        const auto pos=menuMousePosition(nullptr);
        tolerance=read<float>(easyTouch+offsets().stationaryTolerance,-1);
        if(!exceedsDragTolerance({pos.x-menuMouse.press.x,pos.y-menuMouse.press.y},tolerance))return false;
        const int priority=read<int>(easyTouch+offsets().gesturePriority,-1);
        if(priority!=0&&priority!=1){clearMenuMouse(easyTouch);return false;}
    }
    const P slot=menuFingerSlot(easyTouch);
    if(!slot||read<P>(slot)!=menuMouse.finger){clearMenuMouse(easyTouch);return false;}

    forwardMouseSample(self,method);
    const P finger=read<P>(slot);
    if(!classIs(finger,"Finger")||read<int>(finger+offsets().fingerIndex,-1)!=0||(menuMouse.finger&&finger!=menuMouse.finger)){
        write<P>(slot,0);menuMouse={};return true;
    }
    menuMouse.finger=finger;
    if(seedDrag){
        MenuMousePoint pos{};
        if(!readMemory(finger+offsets().fingerPosition,&pos,sizeof(pos))){clearMenuMouse(easyTouch);return true;}
        const MenuMousePoint delta{pos.x-menuMouse.press.x,pos.y-menuMouse.press.y};
        if(!exceedsDragTolerance(delta,tolerance)){clearMenuMouse(easyTouch);return true;}

        // Native press hit-testing uses the original cursor position. Then
        // outer EasyTouch.Update processes the first real movement this frame.
        write<MenuMousePoint>(finger+offsets().fingerPosition,menuMouse.press);
        write<MenuMousePoint>(finger+offsets().fingerDelta,{});
        write<int>(finger+offsets().fingerPhase,phaseBegan);
        menuFingerStart(self,0,nullptr);
        if(!enabled||!windowFocused||captured||cursor!=1000||topUiContext()!=page||
           menuFingerSlot(easyTouch)!=slot||read<P>(slot)!=finger){
            clearMenuMouse(easyTouch);return true;
        }
        write<MenuMousePoint>(finger+offsets().fingerPosition,pos);
        write<MenuMousePoint>(finger+offsets().fingerDelta,delta);
        write<int>(finger+offsets().fingerPhase,phaseMoved);
    }else if(up&&!held){
        if(!allowTap){
            const int gesture=read<int>(finger+offsets().fingerGesture,-1);
            if(gesture!=gestureDrag&&gesture!=gestureSwipe)write<int>(finger+offsets().fingerPhase,phaseCanceled);
        }
        menuMouse={}; // Let native OneFinger consume the release/cancel.
    }
    return true;
}

void installMenuMouseDrag(P address){
    for(const auto& pin:profile::active->menuMousePins){unsigned char bytes[16]{};
        if(!readMemory(address+pin.rva,bytes,16)||std::memcmp(bytes,pin.bytes,16))return;
    }
    menuOwnsCursor=(decltype(menuOwnsCursor))(address+profile::active->menuMouseOwnsCursor);
    menuMousePosition=(decltype(menuMousePosition))(address+profile::active->menuMousePosition);
    menuFingerStart=(decltype(menuFingerStart))(address+profile::active->menuMouseTouchStart);
    menuDragReady=true;
}
