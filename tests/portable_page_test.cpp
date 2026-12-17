#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
using P=uintptr_t;
P manager=0x100;
unsigned char memory[0x1000]{};
const char* page="MonoInLevelMainPage";
std::atomic<bool> enabled{true},windowFocused{true};
int stage=2,cursor=-1;
int64_t clockMs=10000;
int64_t nowMs(){return clockMs;}
void log(const char*){}
template<class T>T read(P p){assert(p+sizeof(T)<=sizeof(memory));T v;std::memcpy(&v,memory+p,sizeof(v));return v;}
template<class T>void put(P p,T v){assert(p+sizeof(T)<=sizeof(memory));std::memcpy(memory+p,&v,sizeof(v));}
bool classIs(P p,const char* name){
    return (p==0x400&&!std::strcmp(name,"Stack`1"))||(p==0x900&&!std::strcmp(name,page));
}
bool open(void* action,void* area){assert(!action&&!area);return true;}
#include "profile.hpp"
#include "crafting.hpp"
#include "expedition.hpp"

int main(){
    auto mock=profile::cn;
    mock.openExpedition=(P)&open;
    profile::active=&mock;
    put<P>(manager+0x190,0x400);put<P>(0x418,0x500);put<int>(0x420,2);
    put<int>(0x424,500); // stack version exceeds capacity
    put<int>(0x518,8);put<P>(0x528,0x700);put<P>(0x7e0,0x900);
    assert(topUiContext()==0x700&&effectiveCursor(-1)==1000&&effectiveCursor(1000)==1000);
    expeditionEnabled=true;requestExpedition();updateExpedition(0);
    assert(expeditionStatus==2);
    page="MonoExplorationDetail";updateExpedition(0);assert(expeditionStatus==2);
    page="MonoExplorePage";updateExpedition(0);assert(expeditionStatus==3&&expeditionOpened==1);
    clockMs+=9000;updateExpedition(0);assert(expeditionStatus==3&&!expeditionAwaitUntil);
    page="MonoSynthesisPage";assert(contextPageIs(topUiContext(),u"SynthesisPage"));
    page="MonoSynthesisDetail";assert(!contextPageIs(topUiContext(),u"SynthesisPage"));
    put<int>(0x420,9);assert(!topUiContext());
    assert(effectiveCursor(-1)==-1);
    profile::active=&profile::global;
    put<P>(manager+0x40,0x400);put<P>(0x410,0x500);put<int>(0x424,2);put<P>(0x890,0x900);
    page="MonoInLevelMainPage";
    assert(contextPageIs(topUiContext(),u"InLevelMainPage")&&effectiveCursor(-1)==1000);
    put<int>(0x424,1);
    assert(effectiveCursor(-1)==-1);
    puts("PASS: 7.3 UI stack, exact page components and expedition confirmation");
}
