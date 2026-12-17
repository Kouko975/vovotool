#include <cassert>
#include <cstdio>
#include <limits>
#include "module.cpp"

namespace {
P handler,eventData,request;
void* method=(void*)0x1234;
int observedMode,eventCalls,screenCalls,serverCalls;
float observedDelay,observedIn,observedHold,observedOut;
bool changeMode,failRequest;
bool eventOriginal(void* self,void* event,void* info){
    assert((P)self==handler&&(P)event==eventData&&info==method);
    eventCalls++;
    observedMode=read<int>(eventData+offsets().transmitMode);
    if(changeMode)write<int>(eventData+offsets().transmitMode,1);
    return true;
}
void screenOriginal(void* self,float in,float hold,float out,void* start,void* finish,
                    void* task,void* text,bool disableAsync,void* info){
    assert((P)self==handler&&start==(void*)1&&finish==(void*)2&&task==(void*)3);
    assert(text==(void*)4&&!disableAsync&&info==method);
    screenCalls++;observedIn=in;observedHold=hold;observedOut=out;
}
bool serverOriginal(void* self,void* data,void* info){
    assert((P)self==handler&&(P)data==request&&info==method);
    serverCalls++;
    observedDelay=read<float>(request+offsets().transmitCloseDelay);
    if(failRequest)throw 1;
    return false;
}
void exercise(const profile::Profile& config){
    profile::active=&config;
    const auto& l=config.layout;
    alignas(16) unsigned char bytes[0x600]{};
    handler=(P)bytes;eventData=handler+0x100;request=handler+0x200;
    auto object=[&](P obj,const char* name){
        write<P>(obj,obj+0x300);
        write<P>(obj+0x300+l.className,(P)name);
    };
    object(handler,config.classes.transmitHandler);
    object(eventData,config.classes.transmitEvent);
    write<int>(eventData+l.transmitEventId,0x60);
    teleport::originalEvent=eventOriginal;
    teleport::originalByServer=serverOriginal;
    teleport::originalBlackScreen=screenOriginal;
    teleport::status=1;teleport::requested=false;windowFocused=true;enabled=false;
    teleport::animations=0;teleport::fades=0;teleport::delays=0;
    const P modeField=eventData+l.transmitMode,delayField=request+l.transmitCloseDelay;
    auto mode=[&](int value,int expected){
        write<int>(modeField,value);
        int before=eventCalls;
        assert(teleport::onEvent((void*)handler,(void*)eventData,method));
        assert(eventCalls==before+1&&observedMode==expected);
        assert(read<int>(modeField)==(changeMode?1:value));
    };
    base=0x100000;
    const P caller=base+config.transmitFadeCall+4;
    auto fade=[&](P from,float seconds,bool shorten){
        int before=screenCalls;
        teleport::dispatchBlackScreen(from,(void*)handler,.5f,seconds,.5f,
            (void*)1,(void*)2,(void*)3,(void*)4,false,method);
        assert(screenCalls==before+1&&observedIn==(shorten?0:.5f)&&observedOut==observedIn);
        assert(observedHold==(shorten?0:seconds));
    };
    auto delay=[&](float value,bool shorten){
        int before=serverCalls;
        write<float>(delayField,value);
        assert(!teleport::byServer((void*)handler,(void*)request,method));
        assert(serverCalls==before+1&&observedDelay==(shorten?0:value));
        assert(read<float>(delayField)==value);
    };
    auto unchanged=[&](){mode(2,2);fade(caller,1,false);delay(1,false);};
    unchanged();
    teleport::requested=true;windowFocused=false;unchanged();
    windowFocused=true;teleport::status=-2;unchanged();
    teleport::status=1;
    write<int>(eventData+l.transmitEventId,0x61);mode(2,2);
    write<int>(eventData+l.transmitEventId,0x60);
    object(eventData,"OtherEvent");mode(2,2);
    object(eventData,config.classes.transmitEvent);
    mode(-1,-1);mode(10,10);mode(3,3);mode(5,5);
    fade(caller+4,1,false);fade(caller,2,false);
    delay(-1,false);delay(0,false);delay(std::numeric_limits<float>::infinity(),false);
    assert(!teleport::animations&&!teleport::fades&&!teleport::delays);
    mode(0,3);mode(2,3);mode(7,3);
    fade(caller,1,true);delay(1.25f,true);
    assert(teleport::animations==3&&teleport::fades==1&&teleport::delays==1);
    changeMode=true;mode(2,3);changeMode=false;
    failRequest=true;
    try{teleport::byServer((void*)handler,(void*)request,method);assert(false);}
    catch(int){assert(read<float>(delayField)==1.25f);}
    failRequest=false;
    teleport::requested=false;unchanged();
}
}
int main(){
    exercise(profile::cn);exercise(profile::global);
    puts("PASS: teleport event modes, caller-specific fade, callback forwarding, delay restoration and toggles");
}
