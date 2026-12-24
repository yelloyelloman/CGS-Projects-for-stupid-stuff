#define FOLLOW_TEST
#include "follow_v2.c"
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); return 1; } } while(0)
static BYTE ui[256],player[0x500],widget[256],units[5][4096],table[256];

static int groups,errors;
static void put(BYTE *to,const void *value) { memcpy(to,&value,4); }
static int __attribute__((thiscall,noinline)) mock_down(BYTE *u) { return u[20]; }
static int __attribute__((thiscall,noinline)) mock_side(BYTE *u) { return u[21]; }
static BYTE *__attribute__((thiscall,noinline)) get_target(BYTE *u) {
    return pointer(u+32);
}
static void __attribute__((thiscall,noinline)) group(BYTE *who) {
    if (who!=units[0]) errors++;
    groups++;
}


__attribute__((naked)) static void __cdecl run(BYTE *fn,BYTE *context,BYTE *leader) {
    __asm__ volatile(
        "pushl %ebx\n\tpushl %esi\n\t"
        "movl 16(%esp),%esi\n\tmovl 20(%esp),%ebx\n\t"
        "movl %ebx,%ecx\n\tcall *12(%esp)\n\t"
        "popl %esi\n\tpopl %ebx\n\tret\n\t");
}
int main(int argc,char **argv) {
    WCHAR path[MAX_PATH];
    CHECK(argc==2 && MultiByteToWideChar(CP_ACP,0,argv[1],-1,path,MAX_PATH));
    CHECK(matches_file(path));
    CHECK(GetModuleFileNameW(NULL,path,MAX_PATH) && !matches_file(path));
    BYTE *page=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(page);
    BYTE *a=page+0xae8,*b=page+0xe88;
    memcpy(a,expected[0],8); memcpy(b,expected[1],8);
    for(int i=0;i<16;i++) {
        BYTE *p=(i<8?a:b)+(i%8);
        *p^=1;
        CHECK(strstr(install(page),"SKIPPED") && !active);
        *p^=1;
        CHECK(!memcmp(a,expected[0],8) && !memcmp(b,expected[1],8));
    }
    DWORD old;
    CHECK(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old));
    CHECK(strstr(install(page),"APPLIED") && active);
    CHECK(strstr(install(page),"SKIPPED"));
    MEMORY_BASIC_INFORMATION info;
    CHECK(VirtualQuery(page,&info,sizeof info) && info.Protect==PAGE_EXECUTE_READ);
    CHECK(a[1]==0xe8 && b[2]==0xe8 && a[6]==0xe9 && b[7]==0x8b);
    CHECK(VirtualProtect(page,4096,PAGE_READWRITE,&old));
    a[6]=0xc3; b[7]=0xc3; // synthetic return sites
    CHECK(VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old));
    CHECK(FlushInstructionCache(GetCurrentProcess(),page,4096));
    put(ui+0x7c,player); put(ui+0x88,widget); put(player+0x448,units[0]);
    widget[0x81]=5;
    put(table+0x90,(void *)get_target);
    for(int i=0;i<5;i++) {
        put(widget+0xdc+4*i,units[i]);
        put(units[i],table);
        put(units[i]+32,units[0]);
        units[i][0x360]=2; units[i][0xd7c]=1; units[i][0x13e]=0x80;
        units[i][8]=(BYTE)i;
    }
    native_group=group;  side=mock_side; down=mock_down;
    BYTE *reg=units[0]+0x6e8;
    for(int j=1;j<=4;j++) put(units[j]+0x6c8,units[0]);
    for(int i=0;i<1000;i++) {
        int missing=1+i%4;
        int k=0;
        memset(reg,0,16);
        for (int j=1;j<=4;j++) if(j!=missing) put(reg+4*k++,units[j]);
        BYTE snapshot[12];
        memcpy(snapshot,reg,12);
        run((i&1)?a+1:b+2,ui,units[0]);
        CHECK(pointer(reg+12)==units[missing] && !memcmp(snapshot,reg,12));
        run(b+2,ui,units[0]);
        CHECK(pointer(reg+12)==units[missing] && !memcmp(snapshot,reg,12));
    }
    CHECK(groups==2000 && !errors);
    put(reg+12,ui);
    run(a+1,ui,units[0]); CHECK(pointer(reg+12)==ui);
    put(reg+12,NULL);
    units[4][0x360]=0;
    run(a+1,ui,units[0]); CHECK(!pointer(reg+12));
    units[4][0x360]=2;
    put(units[4]+0x6c8,NULL);
    run(a+1,ui,units[0]); CHECK(!pointer(reg+12));
    put(units[4]+0x6c8,units[0]);
    units[1][20]=1;
    run(a+1,ui,units[0]); CHECK(!pointer(reg+12));
    units[1][20]=0;
    widget[0x81]=4;
    run(a+1,ui,units[0]); CHECK(!pointer(reg+12));
    widget[0x81]=5;
    put(reg+8,units[1]);
    run(a+1,ui,units[0]); CHECK(!pointer(reg+12));
    put(reg+8,NULL);
    run(a+1,ui,units[0]); CHECK(!pointer(reg+12));
    CHECK(VirtualFree(page,0,MEM_RELEASE));
    puts("PASS both sites, 1000 simulated registrations, idempotence, occupied, missing links, invalid rosters, guards and hash");
    return 0;
}
