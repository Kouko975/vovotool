#include <cassert>
#include <cstdio>
#include <vector>
#include "module.cpp"

static P pressed;
static void fakePress(void* button,void* method){
    assert(!pressed&&!method);
    pressed=(P)button;
}

static void exercise(profile::Profile config){
    profile::active=&config;
    const auto& l=config.layout;
    std::vector<unsigned char> memory(0x10000);
    P next=(P)memory.data();
    auto object=[&](P slot,const char* type){
        P obj=next;next+=0x500;
        if(slot)write<P>(slot,obj);
        write<P>(obj,obj+0x400);
        write<P>(obj+0x400+l.className,(P)type);
        return obj;
    };
    manager=object(0,"Manager");
    P stack=object(manager+l.managerStack,"Stack`1");
    P contexts=object(stack+l.stackItems,"Context[]");
    write<int>(stack+l.stackCount,1);
    write<int>(contexts+l.arrayLength,1);
    P context=object(contexts+l.arrayData,"Context");
    P page=object(context+l.pageComponent,"MonoInLevelMainPage");
    P panel=object(page+l.mainInteePanel,"MonoInteePanel");
    P pickup=object(panel+l.pickupPanel,"MonoReusableList");
    P rows=object(pickup+l.pickupRows,"List`1");
    P items=object(rows+l.listItems,"MonoReusableListItem[]");
    write<int>(rows+l.listCount,3);
    write<int>(items+l.arrayLength,3);
    auto option=[&](int index,const std::u16string& name){
        P row=object(items+l.arrayData+index*sizeof(P),"MonoPickupListItem");
        P text=object(row+l.pickupText,"Text");
        P label=object(text+l.labelString,"String");
        write<int>(label+l.stringLength,name.size());
        std::memcpy((void*)(label+l.stringData),name.data(),name.size()*2);
        P button=object(row+l.pickupButton,"Button");
        write<P>(button+l.nativeObject,1);
        write<uint8_t>(button+l.buttonInteractable,1);
        write<uint8_t>(button+l.buttonGroupAllowed,1);
        object(button+l.buttonClick,"ButtonClickedEvent");
        return button;
    };
    option(0,u"调查");
    P mint=option(1,u"薄荷"),flower=option(2,u"甜甜花");
    for(auto& attempt:pickupRecent)attempt={};
    pickupAttempts=0;
    setPickupNames({u"薄荷",u"甜甜花"});
    enabled=true;windowFocused=true;stage=2;cursor=-1;pickupStatus=1;
    auto scan=[&](){
        pressed=0;pickupNextScan=0;
        updatePickup((P)fakePress-config.pickupPress);
        return pressed;
    };
    pickupStatus=-1;assert(!scan());pickupStatus=1;
    windowFocused=false;assert(!scan());windowFocused=true;
    cursor=0;assert(!scan());cursor=-1;
    write<int>(items+l.arrayLength,2);assert(!scan());write<int>(items+l.arrayLength,3);
    write<P>(panel+l.pickupPanel,0);write<P>(panel+0x20,pickup);assert(!scan());
    write<P>(panel+l.pickupPanel,pickup);
    write<P>(context+l.pageComponent,object(0,"MonoInLevelMapPage"));assert(!scan());
    write<P>(context+l.pageComponent,page);
    write<uint8_t>(mint+l.buttonGroupAllowed,0);
    assert(scan()==flower&&pickupAttempts==1);
    assert(!scan());
    write<uint8_t>(mint+l.buttonGroupAllowed,1);
    assert(scan()==mint&&pickupAttempts==2);
    assert(!scan());
    setPickupNames({});
    for(auto& attempt:pickupRecent)attempt={};
    assert(!scan());
}
int main(){
    exercise(profile::cn);
    exercise(profile::global);
    puts("PASS: both pickup layouts, list isolation, focus, disabled buttons and cooldown");
}
