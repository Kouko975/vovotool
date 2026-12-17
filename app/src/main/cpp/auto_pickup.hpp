#pragma once
// Only the active pickup list is eligible. The adjacent dialog list uses the
// same item class, so never search the page by item type or simulate a generic F.
using PickupNames=std::unordered_set<std::u16string>;
PickupNames pickupNames;
std::mutex pickupMutex;
std::atomic<int> pickupStatus{0},pickupAllowed{0},pickupAttempts{0};
int64_t pickupNextScan=0;
struct PickupAttempt {
    P button=0;
    std::u16string label;
    int64_t until=0;
};
PickupAttempt pickupRecent[10];
size_t pickupSlot=0;

void setPickupNames(PickupNames names){
    std::lock_guard<std::mutex> lock(pickupMutex);
    pickupNames.swap(names);
    pickupAllowed=static_cast<int>(pickupNames.size());
}

P findPickupButton(int64_t now){
    const auto& l=offsets();
    const P context=topUiContext();
    if(!contextPageIs(context,u"InLevelMainPage"))return 0;
    const P page=read<P>(context+l.pageComponent);
    const P panel=read<P>(page+l.mainInteePanel);
    if(!classIs(panel,"MonoInteePanel"))return 0;
    const P pickup=read<P>(panel+l.pickupPanel);
    if(!classIs(pickup,"MonoReusableList"))return 0;
    const P rows=read<P>(pickup+l.pickupRows);
    if(!classIs(rows,"List`1"))return 0;
    const int count=read<int>(rows+l.listCount);
    if(count<1||count>32)return 0;
    const P items=read<P>(rows+l.listItems);
    const int capacity=read<int>(items+l.arrayLength);
    if(capacity<count||capacity>256)return 0;
    std::lock_guard<std::mutex> lock(pickupMutex);
    for(int i=0;i<count;i++){
        const P row=read<P>(items+l.arrayData+i*sizeof(P));
        if(!classIs(row,"MonoPickupListItem"))continue;
        const P text=read<P>(row+l.pickupText);
        std::u16string label;
        if(!classIs(text,"Text")||!readManagedText(read<P>(text+l.labelString),label)||
           !pickupNames.count(label))continue;
        const P button=read<P>(row+l.pickupButton);
        if((!classIs(button,"Button")&&!classIs(button,"HoYoButton"))||
           !read<P>(button+l.nativeObject)||read<uint8_t>(button+l.buttonInteractable)!=1||
           read<uint8_t>(button+l.buttonGroupAllowed)!=1||
           !classIs(read<P>(button+l.buttonClick),"ButtonClickedEvent"))continue;
        bool recent=false;
        for(const auto& entry:pickupRecent){
            if(entry.until>now&&entry.button==button&&entry.label==label){recent=true;break;}
        }
        if(recent)continue;
        pickupRecent[pickupSlot]={button,std::move(label),now+1500};
        pickupSlot=(pickupSlot+1)%std::size(pickupRecent);
        return button;
    }
    return 0;
}

void updatePickup(P b){
    if(!pickupAllowed||pickupStatus!=1||!windowFocused||stage<1||(enabled&&(stage!=2||cursor!=-1)))return;
    const int64_t now=nowMs();
    if(now<pickupNextScan||now<focusWarmUntil)return;
    pickupNextScan=now+180;
    try{
        const P button=findPickupButton(now);
        if(!button||!windowFocused||!pickupAllowed)return;
        // Press checks active/interactable and invokes the game's own onClick.
        // It may recycle the entire list synchronously. Never retain a row to invoke later.
        using Press=void(*)(void*,void*);
        pickupAttempts++;
        reinterpret_cast<Press>(b+profile::active->pickupPress)((void*)button,nullptr);
    }catch(...){
        pickupStatus=-2;
        log("Pickup button failed; auto pickup disabled for this process");
    }
}
