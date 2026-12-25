#define MOCK
#include "follow_diag.c"
#undef NDEBUG
#include <assert.h>
static BYTE player[0x500],ui[0x100],u[6][0x1000],objects[6][0x110],manager[20];
static DWORD table[2];
static void put(BYTE *b,DWORD v){memcpy(b,&v,4);}
static void configure(int leader,unsigned mask){
    put(player+0x448,(DWORD)u[leader]);
    int slot=0;
    for(int i=0;i<6;i++){
        put(u[i]+0x3a0,i==leader?(DWORD)player:0);
        put(u[i]+0x6c8,i==leader?0:(DWORD)u[leader]);
        put(u[i]+0x360,i==leader?1:2);
        put(u[i]+0x364,6);
        put(u[i]+0x5e0,(i==leader||(mask&(1u<<i)))?0:0x80000);
        if(mask&(1u<<i))put(u[leader]+0x6e8+4*slot++,(DWORD)u[i]);
    }
    while(slot<4)put(u[leader]+0x6e8+4*slot++,0);
}
int main(void){
    assert(baseline()&&!mission()&&!moduleAt(NULL,ROOT L"ConflictGlobal.exe"));
    puts("PASS executable, DAT and DLL hashes, foreign host refusal");
    Globals g={(DWORD)manager,(DWORD)ui,1,0,0};
    manager[16]=1;manager[17]=2;put(manager+4,(DWORD)table);table[1]=(DWORD)u[5];
    put(ui,0x6ccc68);put(ui+0x7c,(DWORD)player);put(player,0x6c3fa4);
    for(int i=0;i<6;i++){
        put(u[i],0x6ca098);put(u[i]+8,ids[i]);
        if(i)put(u[i]+0x18,(DWORD)u[i-1]);
        put(u[i]+0x30,(DWORD)objects[i]);put(u[i]+0x13c,0x43340000);
        put(objects[i]+0xc8,i&1?0x40:0);
        put(objects[i]+0x60,0x40000000);put(objects[i]+0x104,0x3f800000);
        put(u[i]+0x28c,0x40400000);put(u[i]+0x298,0x40800000);
    }
    char line[3072];
    Sample s,old;
    configure(0,0x32);
    assert(!snapshot(&g,&s)&&s.owned==0x3e&&s.follow==0x3e&&missing(&s)==12&&s.pending==12);
    assert(format(line,sizeof line,123,&s)&&strstr(line,"leader=0 slots=1,364,365,-1")&&
           strstr(line,"missing=0C pending=0C")&&strstr(line,"id=2 owner=0 state=2 sub=6 bit=1"));
    assert(s.unit[0].pos.x==1&&s.unit[1].pos.x==2&&s.unit[1].a.x==3&&s.unit[1].b.x==4);
    assert(!format(line,20,0,&s)&&!format(line,120,0,&s));
    old=s;configure(1,0x3c);
    assert(!snapshot(&g,&s)&&changed(&s,&old)&&s.owned==0x3d&&missing(&s)==1&&s.pending==1);
    assert(format(line,sizeof line,457,&s)&&strstr(line,"leader=1 slots=2,3,364,365"));
    assert(!due(&s,&s,499)&&due(&s,&s,500));
    old=s;put(u[0]+0x5e0,0);assert(!snapshot(&g,&s)&&due(&s,&old,100)&&missing(&s)==1);
    puts("PASS both logged roster patterns, flag independent of membership, transform branches, vectors, log bounds");
    unsigned tests=0;
    for(int l=0;l<6;l++)for(unsigned m=0;m<64;m++){
        if((m&(1u<<l))||__builtin_popcount(m)>4)continue;
        configure(l,m);
        assert(!snapshot(&g,&s)&&s.leader==l&&s.registered==m&&missing(&s)==(63u^m^(1u<<l)));
        tests++;
    }
    assert(tests==186);
    configure(0,0);
    for(int i=1;i<6;i++){
        put(u[i]+0x360,1);put(u[i]+0x6c8,0);put(u[i]+0x5e0,0);
    }
    assert(!snapshot(&g,&s)&&!missing(&s)&&!due(&s,&s,1999)&&due(&s,&s,2000));
    put(u[0]+0x6e8,123);assert(!snapshot(&g,&s)&&s.slots[0]==-2);
    put(u[0]+0x18,(DWORD)u[5]);assert(snapshot(&g,&s));put(u[0]+0x18,0);
    table[1]=(DWORD)u[4];assert(snapshot(&g,&s));table[1]=(DWORD)u[5];
    g.mode=1;assert(snapshot(&g,&s));g.mode=0;
    g.count=2;assert(snapshot(&g,&s));g.count=1;
    put(u[5]+0x30,1);assert(snapshot(&g,&s));
    puts("PASS 186 leader/slot combinations, Halt, external slots, cycle, incomplete roster, context and invalid pointer guards");
    return 0;
}
