#include <cassert>
#include <cstdio>
#include <vector>
#include "module.cpp"

void checkBuildId(const profile::Profile& correct,const profile::Profile& other){
    struct Note {
        Elf64_Nhdr header;
        char vendor[4];
        unsigned char id[20];
    } note{{4,20,NT_GNU_BUILD_ID},{'G','N','U',0},{}};
    std::memcpy(note.id,correct.buildId,sizeof(note.id));
    Elf64_Phdr segment{};
    segment.p_type=PT_NOTE;
    segment.p_memsz=sizeof(note);
    dl_phdr_info info{};
    info.dlpi_addr=(P)&note;
    info.dlpi_phdr=&segment;
    info.dlpi_phnum=1;
    assert(matchesBuild(info,correct)&&!matchesBuild(info,other));
    segment.p_memsz--;
    assert(!matchesBuild(info,correct));
    note.header.n_descsz=UINT32_MAX;
    assert(!matchesBuild(info,correct));
    info.dlpi_phnum=0;
    assert(!matchesBuild(info,correct));
}

void checkInput(const profile::Profile& config,const profile::Profile& other){
    auto test=config;
    test.singletonRoot=8;
    profile::active=&test;
    const auto& l=config.layout;
    std::vector<unsigned char> memory(0x20000);
    P start=(P)memory.data(),root=start+0x100;
    write<P>(start+8,root);
    P next=start+0x10000;
    auto object=[&](P slot,const char* name){
        P obj=next;next+=0x800;
        write<P>(slot,obj);write<P>(obj,obj+0x500);
        write<P>(obj+0x500+l.className,(P)name);
        return obj;
    };
    object(root+l.rootManager,config.classes.manager);
    P in=object(root+l.rootInput,config.classes.input);
    P vars=object(root+l.rootConfig,"ConfigVars");
    object(vars+l.configPlatform,"PlatformVars");
    P sources=object(root+l.rootSources,"Sources");
    P kb=object(root+l.rootKeyboard,"Keyboard");
    P m=object(sources+l.sourcesMouse,"Mouse");
    P bind=object(in+l.inputBinding,config.classes.binding);
    object(bind+l.bindingPlayer,"Player");
    object(m+l.mouseSource,"UnityUnifiedMouseSource");
    object(kb+l.keyboardSource,"UnityUnifiedKeyboardSource");
    assert(ready(start));
    test.layout=other.layout;
    assert(!ready(start));
    test.layout=l;
    write<P>(bind+l.bindingPlayer,0);
    assert(!ready(start));
    profile::active=&config;
}

int main(){
    checkBuildId(profile::cn,profile::global);
    checkBuildId(profile::global,profile::cn);
    checkInput(profile::cn,profile::global);
    checkInput(profile::global,profile::cn);
    puts("PASS: CN and global Build IDs, malformed notes, input chains and wrong-region rejection");
}
