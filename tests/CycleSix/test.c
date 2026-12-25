#define MOCK
#include "control.c"
#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
static BYTE player[0x500],ui[0x100],w[0x140],u[6][0x1000],r[6][0x244],objects[6][0x14],manager[20];
static DWORD table[2],calls;
static BOOL reject,down;
static void put(BYTE *b,DWORD v){memcpy(b,&v,4);}
static int TC isDown(DWORD unit){assert(unit);return down;}
static int TC side(DWORD unit){assert(unit);return 0;}
static DWORD TC request(DWORD p,DWORD to){
    assert(p==(DWORD)player&&to);
    calls++;
    if(reject)return 0;
    put((BYTE*)word(player+0x448)+0x3a0,0);
    put(player+0x448,to);put((BYTE*)to+0x3a0,p);
    return 1;
}
static void verifyImage(void){
    HANDLE f=CreateFileW(ROOT L"ConflictGlobal.exe",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    assert(f!=INVALID_HANDLE_VALUE);
    HANDLE map=CreateFileMappingW(f,NULL,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,NULL);
    assert(map);
    BYTE *base=MapViewOfFile(map,FILE_MAP_READ,0,0,0);assert(base);
    for(unsigned i=0;i<sizeof signatures/sizeof *signatures;i++)
        assert(!memcmp(base+(signatures[i].va-0x400000),signatures[i].bytes,12));
    UnmapViewOfFile(base);CloseHandle(map);CloseHandle(f);
}
int main(void){
    assert(baseline());verifyImage();
    puts("PASS host, mission DAT/DLL SHA-256 and all 16 mapped signatures, no execution");
    Native api={isDown,side,request};
    Globals g={(DWORD)manager,(DWORD)ui,1,0,0};
    manager[16]=1;manager[17]=2;put(manager+4,(DWORD)table);table[1]=(DWORD)u[5];
    put(ui,0x6ccc68);put(ui+0x7c,(DWORD)player);put(ui+0x88,(DWORD)w);
    put(w,0x6cc998);put(w+0x18,0x27edfb96);put(w+0x20,0x0370c1ff);w[0x81]=5;w[0x3c]=2;
    put(w+0xd8,(DWORD)player);put(player,0x6c3fa4);
    for(int i=0;i<6;i++){
        put(u[i],0x6ca098);put(u[i]+8,ids[i]);
        if(i)put(u[i]+0x18,(DWORD)u[i-1]);
        put(u[i]+0x24,(DWORD)r[i]);put(u[i]+0x30,(DWORD)objects[i]);
        r[i][0x243]=i<4?3-i:0;u[i][0xd7c]=255;
        put(u[i]+0x13c,0x43340000);
    }
    Snapshot s;
    int index;
    Outcome o={0};
    Toggle t={-1,-1};
    for(int missing=5;missing>=0;missing--){
        int leader=(missing+1)%6;
        for(int i=0,j=0;i<6;i++){
            put(u[i]+0x3a0,i==leader?(DWORD)player:0);
            if(i!=missing)put(w+0xdc+4*j++,(DWORD)u[i]);
        }
        put(player+0x448,(DWORD)u[leader]);
        assert(!snapshot(&g,&s)&&s.leader==leader&&s.extra==missing);
        assert(!choose(&s,&t,&index)&&index==missing);
        assert(!attempt(&s,index,&t,&api,&o)&&o.paired&&o.result==1);
        assert(!snapshot(&g,&s)&&s.leader==missing);
        assert(!choose(&s,&t,&index)&&index==leader);
        s.members[leader].flags=0;assert(choose(&s,&t,&index));s.members[leader].flags=255;
        assert(!attempt(&s,index,&t,&api,&o)&&o.paired&&t.requested==-1);
        assert(!snapshot(&g,&s)&&s.leader==leader);
    }
    for(int ev=0x17;ev<=0x18;ev++)for(unsigned mask=1;mask<32;mask++){
        Snapshot copy=s;
        int row,step=ev==0x17?1:-1,first=step>0?0:4,last=4-first;
        while(!(mask&(1u<<first)))first+=step;
        while(!(mask&(1u<<last)))last-=step;
        copy.selected=first;copy.leader=copy.order[last];
        assert(route(&copy,ev,mask,&row)==(first==last?PASS:ENTER));
        copy.leader=copy.extra;
        assert(route(&copy,ev,mask,&row)==EXIT_EXTRA && row==first);
        assert(route(&copy,0x21,mask,&row)==PASS);
    }
    puts("PASS both directions, 31 visible masks, native fallback");
    assert(calls==12 && s.extra==0 && !choose(&s,&t,&index));
    down=TRUE;assert(attempt(&s,index,&t,&api,&o)&&calls==12);down=FALSE;
    reject=TRUE;assert(!attempt(&s,index,&t,&api,&o)&&!o.paired&&!o.result&&calls==13&&t.requested==-1);
    put(u[0]+0x3a0,1);assert(attempt(&s,index,&t,&api,&o)&&calls==13);put(u[0]+0x3a0,0);
    s.members[0].hp=0;assert(choose(&s,&t,&index));
    s.members[0].hp=NAN;assert(choose(&s,&t,&index));
    s.members[0].hp=170;s.members[0].vehicle=1;assert(choose(&s,&t,&index));
    s.members[0].vehicle=0;s.members[0].flags=1;assert(choose(&s,&t,&index));
    g.mode=1;assert(snapshot(&g,&s));g.mode=0;
    g.count=2;assert(snapshot(&g,&s));g.count=1;
    w[0x81]=4;assert(snapshot(&g,&s));w[0x81]=5;
    put(u[0]+0x18,table[1]);assert(snapshot(&g,&s));put(u[0]+0x18,0);
    put(w+0xdc,word(w+0xe0));assert(snapshot(&g,&s));
    Key k={0};
    assert(!edge(&k,1,1,1,10)&&!edge(&k,1,1,0,50)&&edge(&k,1,1,1,70));
    assert(!edge(&k,1,1,0,75)&&!edge(&k,1,1,1,80)&&!edge(&k,1,1,1,3000));
    assert(!edge(&k,0,1,1,3100)&&!edge(&k,1,1,1,3300));
    assert(!edge(&k,1,0,0,3400)&&!edge(&k,1,0,1,3500)&&!edge(&k,1,1,1,3610));
    assert(!edge(&k,1,1,0,3700)&&edge(&k,1,1,1,3800));
    puts("PASS 6 round trips, x86 thiscall mock, refusal, ineligible units, malformed roster, focus, repeat and debounce");
    return 0;
}
