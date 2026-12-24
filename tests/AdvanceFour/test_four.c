#define FOUR_TEST
#include "advance_four.c"
#define CHECK(x) do { if (!(x)) {fprintf(stderr,"failed line %d: %s\n",__LINE__,#x);return 1;} } while (0)

static BYTE player[0x520],units[5][16];
static Roster simulation;
static int calls;
static BYTE *got_player,*got_unit;
static void __attribute__((thiscall,noinline)) mock(BYTE *self,BYTE *unit) {
    got_player=self;
    got_unit=unit;
    calls++;
}

// Feed the installed code AL=count, EBX=player. Return the stub result in EAX.
__attribute__((naked)) static DWORD __cdecl run(BYTE *site,BYTE *self,DWORD count) {
    __asm__ volatile(
        "pushl %ebx\n\t"
        "movl 12(%esp), %ebx\n\t"
        "movl 16(%esp), %eax\n\t"
        "call *8(%esp)\n\t"
        "popl %ebx\n\t"
        "ret\n\t");
}

int main(int argc,char **argv) {
    CHECK(argc==2);
    WCHAR path[MAX_PATH];
    CHECK(MultiByteToWideChar(CP_ACP,0,argv[1],-1,path,MAX_PATH));
    CHECK(matches_file(path));
    CHECK(GetModuleFileNameW(NULL,path,MAX_PATH));
    CHECK(!matches_file(path));
    BYTE *page=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(page);
    for(size_t i=0;i<sizeof original;i++) {
        memcpy(page,original,sizeof original);
        page[i]^=1;
        CHECK(strstr(install(page),"SKIPPED"));
    }
    memcpy(page,original,sizeof original);
    roster=&simulation;
    give_one=mock;
    for(int i=0;i<4;i++) {
        simulation.unit[i]=units[i];
        units[i][8]=(BYTE)(i+1);
    }
    player[0x4b4]=2;
    player[0x4b5]=3;
    player[0x4d8]=10;
    DWORD old;
    CHECK(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old));
    CHECK(strstr(install(page),"APPLIED"));
    CHECK(strstr(install(page),"SKIPPED"));
    MEMORY_BASIC_INFORMATION info;
    CHECK(VirtualQuery(page,&info,sizeof info) && info.Protect==PAGE_EXECUTE_READ);
    CHECK(resume_one==page+10 && resume_other==page+28);
    CHECK(VirtualProtect(page,4096,PAGE_READWRITE,&old));
    // One returns the original MOV result. Other paths return 99.
    memcpy(page+10,"\x89\xd0\xc3",3);
    memcpy(page+28,"\xb8\x63\x00\x00\x00\xc3",6);
    CHECK(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old));
    CHECK(FlushInstructionCache(GetCurrentProcess(),page,4096));
    for(int i=0;i<=4;i++){
        simulation.count=(BYTE)i;
        CHECK(run(page,player,i)==(i==1?(DWORD)(uintptr_t)units[0]:99));
        CHECK(simulation.count==(i==4?3:i));
        CHECK(calls==(i==4));
    }
    CHECK(got_player==player && got_unit==units[3]);
    for(int i=0;i<4;i++) CHECK(simulation.unit[i]==units[i]);
    simulation.count=4;
    player[0x4d8]=8;
    CHECK(run(page,player,4)==99 && calls==1 && simulation.count==4);
    player[0x4d8]=10;
    simulation.unit[3]=units[0];
    CHECK(run(page,player,4)==99 && calls==1 && simulation.count==4);
    simulation.unit[3]=NULL;
    CHECK(run(page,player,4)==99 && calls==1 && simulation.count==4);
    simulation.unit[3]=units[3];
    memcpy(player+0x448,&simulation.unit[3],4);
    CHECK(run(page,player,4)==99 && calls==1 && simulation.count==4);
    memset(player+0x448,0,4);
    for (int i=0;i<1000;i++) {
        simulation.count=4;
        CHECK(run(page,player,4)==99 && simulation.count==3);
    }
    CHECK(calls==1001);
    CHECK(VirtualFree(page,0,MEM_RELEASE));
    puts("PASS: host hash, site guards, page permissions, x86 routes 0..4, thiscall, action and roster guards, 1000 repeats");
    return 0;
}
