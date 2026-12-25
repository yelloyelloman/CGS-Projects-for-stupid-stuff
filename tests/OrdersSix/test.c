#define MOCK
#include "orders.c"
#undef NDEBUG
#include <assert.h>
static BYTE player[0x600],ui[0x100],u[6][0x1000],obj[6][0x120],roles[6][0x250],manager[0x20];
static DWORD table[2],calls,orders[2],nativeCalls,updates,denied;
static Roster sim;
static void put(BYTE *b,DWORD x){memcpy(b,&x,4);}
static int TC friendly(DWORD p){return ((BYTE*)p)[0x15];}
static int TC isDown(DWORD p){return p==denied;}
static int TC allow(DWORD p,DWORD recipient,int arg){assert(p==(DWORD)player&&arg==1);return recipient!=denied;}
static void TC moveOne(BYTE *p,BYTE *recipient){
    assert(p==player&&calls<2&&recipient!=(BYTE*)word(player+0x448));
    orders[calls++]=word(recipient+8);
}
static void TC setTarget(DWORD p,const Vec *v,const Vec *a){
    assert(p!=word(player+0x448));
    memcpy((void*)(p+0x298),v,12);memcpy((void*)(p+0x28c),a,12);
    updates|=1u<<indexOf(word((BYTE*)p+8));
}
static void TC native(DWORD p){assert(p==word(player+0x448));nativeCalls++;}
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


__attribute__((naked)) static void runFollow(BYTE *site,BYTE *leader){
    __asm__ volatile("pushl %esi\n\tmovl 12(%esp),%esi\n\tmovl %esi,%ecx\n\tcall *8(%esp)\n\tpopl %esi\n\tret\n\t");
}
static void setup(int l,unsigned mask){
    memset(u,0,sizeof u);
    trail=(Trail){0};
    updates=calls=0;
    player[0x4b4]=1;player[0x4d0]=10;put(player+0x448,(DWORD)u[l]);
    sim.count=4;
    int k=0,n=0;
    Vec dest[]={{-270,20,0},{280,20,0},{0,20,255},{0,20,-250}};
    for(int i=0;i<6;i++){
        put(u[i],0x6ca098);put(u[i]+8,ids[i]);
        if(i)put(u[i]+0x18,(DWORD)u[i-1]);
        put(u[i]+0x24,(DWORD)roles[i]);roles[i][0x243]=i<4?3-i:0;
        put(u[i]+0x30,(DWORD)obj[i]);put(obj[i]+0x108,0x41a00000);
        put(u[i]+0x13c,0x43340000);u[i][0xd7c]=255;
        if(i==l){put(u[i]+0x3a0,(DWORD)player);continue;}
        if(n<4)sim.unit[n++]=u[i];
        put(u[i]+0x6c8,(DWORD)u[l]);put(u[i]+0x360,2);
        if(mask&(1u<<i)){
            put(u[l]+0x6e8+k*4,(DWORD)u[i]);memcpy(u[i]+0x298,&dest[k++],12);
        }else put(u[i]+0x5e0,0x80004);
    }
}
int main(void){
    assert(baseline()&&!mission());
    HANDLE f=CreateFileW(ROOT L"ConflictGlobal.exe",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    assert(f!=INVALID_HANDLE_VALUE);
    HANDLE map=CreateFileMappingW(f,NULL,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,NULL);assert(map);
    BYTE *base=MapViewOfFile(map,FILE_MAP_READ,0,0,0);assert(base&&verified(base));
    UnmapViewOfFile(base);CloseHandle(map);CloseHandle(f);
    puts("PASS three hashes, no-execute PE mapping, nine site and helper signatures");
    fake=(Globals){(DWORD)manager,(DWORD)ui,1,0,0};
    put(manager+4,(DWORD)table);manager[16]=1;manager[17]=2;table[1]=(DWORD)u[5];
    put(ui,0x6ccc68);put(ui+0x7c,(DWORD)player);put(player,0x6c3fa4);
    assign=setTarget;formation=native;down=isDown;sideOf=friendly;allowed=allow;give_one=moveOne;roster=&sim;
    BYTE *go=VirtualAlloc(NULL,8192,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);assert(go);
    BYTE *follow=go+4096;
    memcpy(go,original,sizeof original);memcpy(follow,callSite,sizeof callSite);
    DWORD old;
    assert(VirtualProtect(go,8192,PAGE_EXECUTE_READ,&old));
    failSecond=TRUE;
    assert(strstr(install(go,follow),"rolled back")&&!ready&&!memcmp(go,original,sizeof original));
    failSecond=FALSE;
    assert(strstr(install(go,follow),"APPLIED")&&ready&&strstr(install(go,follow),"SKIPPED"));
    MEMORY_BASIC_INFORMATION info;
    assert(VirtualQuery(go,&info,sizeof info)&&info.Protect==PAGE_EXECUTE_READ);
    assert(VirtualQuery(follow,&info,sizeof info)&&info.Protect==PAGE_EXECUTE_READ);
    assert(VirtualProtect(go,8192,PAGE_READWRITE,&old));
    memcpy(go+10,"\x89\xd0\xc3",3);memcpy(go+28,"\xb8\x63\x00\x00\x00\xc3",6);
    follow[5]=0xc3;
    assert(VirtualProtect(go,8192,PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),go,8192));
    for(int l=0;l<6;l++)for(unsigned mask=0;mask<64;mask++){
        unsigned count=__builtin_popcount(mask);
        if((mask&(1u<<l))||count<3||count>4)continue;
        setup(l,mask);
        runFollow(follow,u[l]);
        assert(updates==(63u^mask^(1u<<l)));
        Vec prev={0};
        for(int i=0;i<6;i++)if(updates&(1u<<i)){
            assert(word(u[i]+0x5e0)==4);
            Vec v;memcpy(&v,u[i]+0x298,12);assert(distance2(prev,v)>=6400);prev=v;
        }
        for(int j=0;j<4;j++){
            sim.count=(BYTE)j;
            assert(run(go,player,j)==(j==1?(DWORD)sim.unit[0]:99)&&!calls);
        }
        sim.count=4;
        assert(run(go,player,4)==99&&calls==2&&sim.count==3);
        unsigned recipients=(1u<<indexOf(orders[0]))|(1u<<indexOf(orders[1]));
        for(int j=0;j<3;j++)recipients|=1u<<indexOf(word(sim.unit[j]+8));
        assert(recipients==(63u^(1u<<l)));
    }
    assert(nativeCalls==90);
#ifdef CGS_SQUAD_SIZE
    for(int l=0;l<5;l++){
        setup(l,0);
        table[1]=(DWORD)u[4];
        assert(run(go,player,4)==99&&calls==1&&sim.count==3);
        unsigned seen=1u<<indexOf(orders[0]);
        for(int j=0;j<3;j++)seen|=1u<<indexOf(word(sim.unit[j]+8));
        assert(seen==(31u^(1u<<l)));
        runFollow(follow,u[l]);assert(!updates);
        setup(l,0);table[1]=(DWORD)u[3];
        sim.count=3;assert(run(go,player,3)==99&&!calls&&sim.count==3);
        sim.count=4;assert(run(go,player,4)==99&&!calls&&sim.count==4);
    }
    table[1]=(DWORD)u[5];
    puts("PASS all five leaders with four distinct recipients, native four-soldier fallback");
#endif
    puts("PASS x86 bridges, both page protections, rollback, 90 three/four-slot configurations, all six leaders, five distinct recipients");
    setup(0,0x38);put(u[1]+0x360,1);put(u[2]+0x6c8,0);runFollow(follow,u[0]);assert(!updates);
    setup(0,0x38);put(u[1]+0x788,1);denied=(DWORD)u[2];runFollow(follow,u[0]);assert(!updates);
    setup(0,0x38);denied=(DWORD)u[5];run(go,player,4);assert(calls==1&&sim.count==3);denied=0;
    setup(0,0x38);u[5][0x15]=1;runFollow(follow,u[0]);run(go,player,4);assert(!updates&&!calls);
    setup(0,0x38);fake.mode=1;runFollow(follow,u[0]);run(go,player,4);assert(!updates&&!calls);fake.mode=0;
    setup(0,0x38);player[0x4d0]=8;run(go,player,4);assert(!calls);
    setup(0,0x38);put(u[0]+0x18,(DWORD)u[5]);runFollow(follow,u[0]);assert(!updates);
    setup(0,0x38);put(u[0]+0x6f4,(DWORD)player);runFollow(follow,u[0]);assert(!updates);
    setup(0,0x38);for(int i=0;i<10;i++){
        float x=i*72;memcpy(obj[0]+0x104,&x,4);runFollow(follow,u[0]);
    }
    assert(trail.count==10);
    Vec a,b;memcpy(&a,u[1]+0x298,12);memcpy(&b,u[2]+0x298,12);
    assert(a.x>b.x&&a.x<648&&a.x-b.x>=80);
    puts("PASS Halt, owner change, vehicles, downed, foreign side/slot, wrong mode, action, cycle and separate moving targets");
    return 0;
}
