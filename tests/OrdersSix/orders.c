#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <string.h>

_Static_assert(sizeof(void *) == 4, "Build for Win32 x86");
static const BYTE identity[32] = {
    0xb2,0x31,0xc9,0x1b,0x87,0xbe,0x14,0x51,0x60,0xd9,0xe0,0x6b,0xf8,0xc8,0x89,0x32,
    0x9c,0x2a,0x1f,0x6a,0xd3,0xca,0x35,0x23,0x4d,0xf8,0x9a,0x45,0x4b,0x28,0xb8,0xbd
};

static BOOL matches_digest(const WCHAR *path,const BYTE *expected) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return FALSE;
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    BYTE buf[16384], digest[32];
    DWORD n;
    BOOL match = FALSE;
    if (BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0) < 0 ||
        BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0) < 0) goto done;
    for (;;) {
        if (!ReadFile(f,buf,sizeof buf,&n,NULL)) goto done;
        if (!n) break;
        if (BCryptHashData(hash,buf,n,0) < 0) goto done;
    }
    if (BCryptFinishHash(hash,digest,sizeof digest,0) >= 0)
        match = memcmp(digest,expected,sizeof digest) == 0;
done:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(f);
    return match;
}

#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <stdarg.h>
#define ROOT L"D:\\Games\\CGSMPS\\Conflict Global Terror\\"
static const BYTE missionHash[]={0x6d,0x9c,0x27,0x4e,0xcd,0x3e,0xf0,0x39,0x23,0x24,0x4c,0x2e,0x37,0xb3,0xaf,0xbb,0x23,0x22,0x84,0x50,0x0f,0x8f,0xf2,0x91,0x68,0xa1,0x5b,0x0b,0x3c,0xd2,0xaf,0x28};
#ifdef CGS_SQUAD_SIZE
#include "../SquadSize/mission_check.h"
#else
static BOOL supportedMissionSet(void){return matches_digest(ROOT L"mission01.dat",missionHash);}
#endif
static const BYTE dllHash[]={0xC9,0xD1,0x5A,0xB1,0x39,0xEB,0xD0,0x5F,0x9A,0xDA,0x33,0x6D,0x37,0x1A,0x26,0xDE,0x80,0x51,0x59,0xEF,0xE1,0xC5,0xB5,0x7F,0x16,0x50,0xEB,0xFB,0x5E,0x0D,0xE9,0xE6};
static BOOL baseline(void){
    return matches_digest(ROOT L"ConflictGlobal.exe",identity) &&
        supportedMissionSet() &&
        matches_digest(ROOT L"Mission01.dll",dllHash);
}
static const DWORD ids[6]={0,1,2,3,364,365};
static int indexOf(DWORD id){
    for(int i=0;i<6;i++)if(ids[i]==id)return i;
    return -1;
}
typedef struct { DWORD manager,ui,count,mode; BYTE side; } Globals;
static BOOL readAt(DWORD p,DWORD offset,void *dst,DWORD n){
    SIZE_T got;
    return p>=0x10000 && p<0xfff00000 &&
        ReadProcessMemory(GetCurrentProcess(),(void*)(p+offset),dst,n,&got) && got==n;
}
#define GET(p,off,v) readAt((p),(off),&(v),sizeof(v))
static DWORD word(const BYTE *p){DWORD n;memcpy(&n,p,4);return n;}


#include <stddef.h>
#define TC __attribute__((thiscall))
// The 8-byte aligned site contains cmp al,1 / jne +18 / first 4 bytes of mov.
// Reproduce the MOV for count one and resume at +10 decimal, or +28 otherwise.
static const BYTE original[] = {
    0x3c,0x01,0x75,0x18,0x8b,0x15,0xdc,0xf5,0x71,0x00,0x52,0x8b,0xcb,
    0xe8,0xee,0xf6,0xff,0xff,0x5f,0x5e,0x5b,0x81,0xc4,0xd4,0,0,0,0xc3,
    0x8d,0x83,0xbc,0x04,0,0
};
static const BYTE cap[] = {0x3c,4,0x73,0x5c,0x8b,0x8b,0x48,4,0,0,0x3b,0xf1,0x74,0x4b};
static const BYTE individual[] = {0xff,0x25,0x68,0xd9,0x17,0x01};
typedef struct { BYTE count, pad[3]; BYTE *unit[4]; } Roster;
_Static_assert(offsetof(Roster,unit)==4, "x86 roster layout");
typedef void (__attribute__((thiscall)) *Order)(BYTE *, BYTE *);
volatile Roster *roster;
static Order give_one;
static HANDLE logfile = INVALID_HANDLE_VALUE;
static volatile LONG busy, events;
void *resume_one, *resume_other;

static void note(const char *message) {
    if (logfile == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    char line[384];
    int n=snprintf(line,sizeof line,"%04u-%02u-%02u %02u:%02u:%02u PID %lu %s\r\n",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId(),message);
    DWORD done;
    if (n>0 && (size_t)n<sizeof line) WriteFile(logfile,line,(DWORD)n,&done,NULL);
}

static BOOL moduleAt(HMODULE h,const WCHAR *name){
    WCHAR path[MAX_PATH];
    DWORD n=GetModuleFileNameW(h,path,MAX_PATH);
    return n && n<MAX_PATH && !lstrcmpiW(path,name);
}
static BOOL mission(void){
    HMODULE m=GetModuleHandleW(L"Mission01.dll");
    return m && moduleAt(m,ROOT L"Mission01.dll");
}

typedef struct {float x,y,z;} Vec;
typedef struct {DWORD p[6],leader,player;int index;} Team;
typedef int (TC *Predicate)(DWORD);
typedef int (TC *Permitted)(DWORD,DWORD,int);
typedef void (TC *Assign)(DWORD,const Vec *,const Vec *);
static Predicate down=(Predicate)0x48c040,sideOf=(Predicate)0x48a020;
static Permitted allowed=(Permitted)0x41c700;
static Assign assign=(Assign)0x4cc5a0;
void (TC *formation)(DWORD)=(void (TC *)(DWORD))0x4d0590;
static volatile LONG ready;
#ifdef MOCK
static Globals fake;
#endif
static BOOL context(Globals *g){
#ifdef MOCK
    *g=fake;
#else
    if(!mission()||!GET(0x72fbc4,0,g->count)||!GET(0x6ea200,0,g->mode)||
       !GET(0x71849c,0,g->side)||!GET(0x72fb9c,0,g->ui)||!GET(0x8de7c0,0,g->manager))return FALSE;
#endif
    return g->count==1&&!g->side&&!g->mode;
}
static int find(const Team *t,DWORD p){
    if(p)for(int i=0;i<6;i++)if(t->p[i]==p)return i;
    return -1;
}
// Never infer commandability from the HUD. Use the same side/category as 00422400.
static BOOL team(Team *t,DWORD expected,BOOL allowFive){
    *t=(Team){0};
    Globals g;
    DWORD vt,owner,table,p;
    BYTE dim[2];
    if(!context(&g)||!GET(g.ui,0,vt)||vt!=0x6ccc68||!GET(g.ui,0x7c,t->player)||
       !GET(t->player,0,vt)||vt!=0x6c3fa4||!GET(t->player,0x448,t->leader)||
       t->leader!=expected||!GET(expected,0x3a0,owner)||owner!=t->player||
       !GET(g.manager,0x10,dim)||!dim[0]||dim[1]<2||
       !GET(g.manager,4,table)||!GET(table,4,p))return FALSE;
    for(unsigned j=0;p&&j<64;j++){
        BYTE h[0x28];
        if(!GET(p,0,h))return FALSE;
        int i=indexOf(word(h+8));
        if(i>=0){
            static const BYTE roles[]={3,2,1,0,0,0};
            BYTE role;
            if(t->p[i]||word(h)!=0x6ca098||h[0x15]||
               !GET(word(h+0x24),0x243,role)||role!=roles[i])return FALSE;
            t->p[i]=p;
        }
        p=word(h+0x18);
    }
    t->index=find(t,expected);
    if(p||t->index<0)return FALSE;
    for(int i=0;i<5;i++)if(!t->p[i])return FALSE;
    if(!t->p[5]&&!allowFive)return FALSE;
    return TRUE;
}
static BOOL live(const Team *t,int i){
    DWORD p=t->p[i],owner,vt,id,vehicle,obj;
    BYTE side,flags,special;
    float hp;
    return GET(p,0,vt)&&vt==0x6ca098&&GET(p,8,id)&&id==ids[i]&&
        GET(p,0x15,side)&&!side&&GET(p,0x3a0,owner)&&owner==(i==t->index?t->player:0)&&
        GET(p,0x788,vehicle)&&!vehicle&&GET(p,0x13c,hp)&&isfinite(hp)&&hp>0&&
        GET(p,0xc,obj)&&!(obj&0x1000)&&GET(p,0xd7c,flags)&&(flags&1)&&
        GET(p,0xf9a,special)&&!(special&4)&&sideOf(p)==0&&!down(p);
}
static BOOL same(const Team *t){
    DWORD current;
    return GET(t->player,0x448,current)&&current==t->leader;
}
static BOOL action(DWORD p){
    BYTE count,index;DWORD kind;
    return GET(p,0x4b4,count)&&count&&count<=8&&GET(p,0x4b5,index)&&
        GET(p,0x4d0+8*(index%count),kind)&&kind==10;
}
static BOOL unchanged(BYTE *const group[4]){
    if(roster->count!=4)return FALSE;
    for(int j=0;j<4;j++)if(roster->unit[j]!=group[j])return FALSE;
    return TRUE;
}
__attribute__((used,noinline)) void __cdecl split_four(BYTE *player){
    if(!ready||InterlockedCompareExchange(&busy,1,0))return;
    Team t;
    DWORD leader,p=(DWORD)player;
    BYTE *group[4];
    unsigned seen=0;
    int extra=-1;
    char msg[160];
    const char *why="GO skipped context";
#ifdef CGS_SQUAD_SIZE
    const BOOL allowFive=TRUE;
#else
    const BOOL allowFive=FALSE;
#endif
    if(roster->count!=4||!action(p)||!GET(p,0x448,leader)||!team(&t,leader,allowFive)||
       t.player!=p||!live(&t,t.index))goto done;
    seen=1u<<t.index;
    for(int j=0;j<4;j++){
        group[j]=roster->unit[j];
        int i=find(&t,(DWORD)group[j]);
        why="GO skipped roster";
        if(i<0||(seen&(1u<<i))||!live(&t,i))goto done;
        seen|=1u<<i;
    }
    for(int i=0;i<6;i++)if(!(seen&(1u<<i)))extra=i;
    if(extra<0)goto done;
    // Only the missing fifth needs the native eligibility pass used at 00422482.
    BOOL fifth=t.p[extra]&&live(&t,extra)&&allowed(p,t.p[extra],1)==1;
    why="GO changed during eligibility";
    if(!same(&t)||!unchanged(group)||!action(p))goto done;
    give_one(player,group[3]);
    why="GO changed during fourth";
    if(!unchanged(group))goto done;
    BOOL sent=fifth&&same(&t)&&action(p)&&live(&t,extra);
    if(sent)give_one(player,(BYTE*)t.p[extra]);
    why="GO changed during fifth";
    if(!unchanged(group))goto done;
    roster->count=3;
    if(!t.p[extra]){
        why="GO five-soldier squad, fourth teammate dispatched";
        goto done;
    }
    snprintf(msg,sizeof msg,"GO leader=%lu group=%lu,%lu,%lu fourth=%lu fifth=%lu dispatched=%d",
        ids[t.index],ids[find(&t,(DWORD)group[0])],ids[find(&t,(DWORD)group[1])],
        ids[find(&t,(DWORD)group[2])],ids[find(&t,(DWORD)group[3])],ids[extra],sent);
    why=msg;
done:
    if(InterlockedIncrement(&events)<=96)note(why);
    InterlockedExchange(&busy,0);
}

static BOOL valid(Vec v){
    return isfinite(v.x)&&isfinite(v.y)&&isfinite(v.z)&&
        fabsf(v.x)<1e6f&&fabsf(v.y)<1e6f&&fabsf(v.z)<1e6f;
}
static float distance2(Vec a,Vec b){
    float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
    return x*x+y*y+z*z;
}
static BOOL position(DWORD p,Vec *v){
    DWORD obj,flags;
    return GET(p,0x30,obj)&&GET(obj,0xc8,flags)&&GET(obj,(flags&0x3c0)?0x60:0x104,*v)&&valid(*v);
}
static BOOL follows(DWORD p,DWORD leader){
    DWORD state,owner;
    return GET(p,0x360,state)&&state==2&&GET(p,0x6c8,owner)&&owner==leader;
}
typedef struct {Vec points[12];int count,leader;DWORD tick;unsigned mask;} Trail;
static Trail trail;
static void remember(Trail *h,int leader,unsigned mask,DWORD now,Vec v){
    if(h->count&&(leader!=h->leader||h->mask!=mask||now-h->tick>2200||
        distance2(v,h->points[0])>750*750))h->count=0;
    h->leader=leader;h->mask=mask;h->tick=now;
    if(h->count&&distance2(v,h->points[0])<65*65)return;
    if(h->count<12)h->count++;
    memmove(h->points+1,h->points,(h->count-1)*sizeof(Vec));
    h->points[0]=v;
}
static BOOL spaced(Vec v,const Vec *taken,int n){
    for(int i=0;i<n;i++)if(distance2(v,taken[i])<80*80)return FALSE;
    return TRUE;
}
// Prefer real positions along the leader's recent route. Until the trail fills,
// try an inner point on the line to a fresh native target on the same level.
static BOOL target(const Trail *h,Vec leader,int rank,Vec *taken,int n,int native,Vec *out){
    int preferred=rank?380:235;
    for(int i=1;i<h->count;i++){
        Vec v=h->points[i];
        float d=distance2(v,leader);
        if(d>=preferred*preferred&&d<=650*650&&spaced(v,taken,n)){*out=v;return TRUE;}
    }
    float best=0;
    for(int j=0;j<native;j++){
        Vec b=taken[j];
        float d=distance2(leader,b);
        if(d<130*130||d>500*500||fabsf(b.y-leader.y)>45)continue;
        // Maximize clearance along the segment. Avoid placing a soldier
        // halfway between two native targets if the inner one is occupied.
        for(int step=2;step<=8;step++){
            float f=.1f*step;
            Vec v={leader.x+(b.x-leader.x)*f,leader.y+(b.y-leader.y)*f,
                   leader.z+(b.z-leader.z)*f};
            float gap=distance2(v,leader);
            for(int k=0;k<n;k++)gap=fminf(gap,distance2(v,taken[k]));
            if(gap>=64*64&&gap>best){best=gap;*out=v;}
        }
    }
    if(best>0)return TRUE;
    // A short unobstructed section of trail is preferable to a stale spawn point.
    for(int i=h->count-1;i>0;i--){
        float d=distance2(h->points[i],leader);
        if(d>=80*80&&d<=650*650&&spaced(h->points[i],taken,n)){
            *out=h->points[i];return TRUE;
        }
    }
    return FALSE;
}
static BOOL writable(DWORD address,SIZE_T size){
    MEMORY_BASIC_INFORMATION m;
    return VirtualQuery((void*)address,&m,sizeof m)&&m.State==MEM_COMMIT&&
        (m.Protect==PAGE_READWRITE||m.Protect==PAGE_WRITECOPY)&&
        address-(DWORD)m.BaseAddress+size<=m.RegionSize;
}
static BOOL assignTarget(const Team *t,int i,const DWORD slots[4],Vec v){
    DWORD p=t->p[i],current[4];
    const Vec zero={0};
    if((p&3)||!valid(v)||!same(t)||!live(t,i)||!follows(p,t->leader)||
       !GET(t->leader,0x6e8,current)||memcmp(slots,current,sizeof current)||
       !writable(p+0x28c,24)||!writable(p+0x5e0,4))return FALSE;
    // The game's thiscall copies target first, direction second (ret 8).
    assign(p,&v,&zero);
    Vec check;
    if(!GET(p,0x298,check)||memcmp(&v,&check,sizeof v)||!same(t)||!follows(p,t->leader))return FALSE;
    InterlockedAnd((volatile LONG*)(p+0x5e0),~0x80000L);
    return TRUE;
}
static LONG reports;
static void extend(const Team *t,DWORD now){
    DWORD slots[4];
    Vec taken[6],origin;
    int n=0;
    unsigned registered=0,missing=0,updated=0;
    if(!live(t,t->index)||!position(t->leader,&origin)||!GET(t->leader,0x6e8,slots))return;
    for(int j=0;j<4;j++){
        if(!slots[j])continue;
        int i=find(t,slots[j]);
        if(i<0||i==t->index||(registered&(1u<<i))||!follows(slots[j],t->leader))return;
        registered|=1u<<i;
        Vec v;
        if(GET(slots[j],0x298,v)&&valid(v)&&distance2(v,origin)<800*800)taken[n++]=v;
    }
    if(!registered)return;
    for(int i=0;i<6;i++)if(i!=t->index&&!(registered&(1u<<i))&&
        follows(t->p[i],t->leader)&&live(t,i))missing|=1u<<i;
    if(!missing){trail.count=0;return;}
    remember(&trail,t->index,missing,now,origin);
    int native=n,rank=0;
    for(int i=0;i<6;i++)if(missing&(1u<<i)){
        Vec v;
        if(target(&trail,origin,rank++,taken,n,native,&v)&&assignTarget(t,i,slots,v)){
            taken[n++]=v;
            updated|=1u<<i;
        }
    }
    if(reports<100){
        static unsigned previous;
        static DWORD last;
        unsigned key=(t->index<<12)|(missing<<6)|updated;
        if(key!=previous||now-last>2500){
            char msg[168];
            snprintf(msg,sizeof msg,"FOLLOW t=%lu leader=%lu registered=%02X missing=%02X updated=%02X trail=%d",
                now,ids[t->index],registered,missing,updated,trail.count);
            note(msg);reports++;previous=key;last=now;
        }
    }
}
__attribute__((used,noinline)) void __cdecl postFormation(DWORD leader){
    if(!ready||InterlockedCompareExchange(&busy,1,0))return;
    Team t;
    if(team(&t,leader,FALSE))extend(&t,GetTickCount());
    InterlockedExchange(&busy,0);
}
// The native callee takes ECX=ESI (leader), no stack parameters.
// Preserve its complete x86 return state, including x87 and SSE.
__attribute__((naked)) static void followRoute(void){
    __asm__ volatile(
        "call *_formation\n\t"
        "pushfl\n\tpushal\n\t"
        "movl %esp,%ebp\n\tandl $-16,%esp\n\tsubl $528,%esp\n\t"
        "fxsave 16(%esp)\n\tfninit\n\tcld\n\t"
        "movl %esi,(%esp)\n\tcall _postFormation\n\t"
        "fxrstor 16(%esp)\n\tmovl %ebp,%esp\n\tpopal\n\tpopfl\n\tret\n\t");
}
// Count four originally continues at 4224CC. That block reloads EAX with LEA.
// Preserve the incoming machine state around C, then reproduce the original CMP.
__attribute__((naked)) static void route(void) {
    __asm__ volatile(
        "cmpb $4, %al\n\t"
        "jne 1f\n\t"
        "pushal\n\t"
        "movl %esp, %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $528, %esp\n\t"
        "fxsave 16(%esp)\n\t"
        "cld\n\t"
        "fninit\n\t"
        "movl %ebx, (%esp)\n\t"
        "call _split_four\n\t"
        "fxrstor 16(%esp)\n\t"
        "movl %ebp, %esp\n\t"
        "popal\n\t"
        "1: cmpb $1, %al\n\t"
        "jne 2f\n\t"
        "movl _roster, %edx\n\t"
        "movl 4(%edx), %edx\n\t"
        "jmp *_resume_one\n\t"
        "2: jmp *_resume_other\n\t"
    );
}


static const BYTE callSite[]={0xe8,0xbb,0xdc,0xff,0xff,0x8b,0x86,0x94,6,0,0,0x80,0xa0};
static const BYTE gate[]={0x83,0xec,0x24,0x56,0x8b,0x74,0x24,0x2c,0x85,0xf6,0x57,0x8b};
static const BYTE setter[]={0x56,0x8b,0xf1,0x8b,6,0xff,0x90,0x90,0,0,0,0x85,0xc0,0x74,0x34};
static const BYTE calc[]={0x81,0xec,0x94,0,0,0,0x56,0x8b,0xf1};
static const BYTE downSig[]={0x0f,0xb6,0x41,0x15,0xff,0x25,0x10,0xd5,0x17,0x01};
static const BYTE sideSig[]={0x0f,0xb6,0x41,0x15,0x0f,0xbe,0x15,0x9c,0x84,0x71,0};
static BOOL verified(BYTE *base){
    return !memcmp(base+0x22450,cap,sizeof cap)&&!memcmp(base+0x21bb0,individual,sizeof individual)&&
        !memcmp(base+0x1c700,gate,sizeof gate)&&!memcmp(base+0xcc5a0,setter,sizeof setter)&&
        !memcmp(base+0xd0590,calc,sizeof calc)&&!memcmp(base+0x8c040,downSig,sizeof downSig)&&
        !memcmp(base+0x8a020,sideSig,sizeof sideSig)&&
        !memcmp(base+0x224b0,original,sizeof original)&&!memcmp(base+0xd28d0,callSite,sizeof callSite);
}
#ifdef MOCK
static BOOL failSecond;
#endif
static const char *install(BYTE *go,BYTE *follow){
    BYTE *sites[]={go,follow};
    LONG64 old[2],next[2];
    DWORD prot[2],tmp;
    if(((DWORD)go|(DWORD)follow)&7||memcmp(go,original,sizeof original)||
       memcmp(follow,callSite,sizeof callSite))return "SKIPPED signature";
    resume_one=go+10;resume_other=go+28;
    for(int i=0;i<2;i++){
        memcpy(&old[i],i?callSite:original,8);
        next[i]=old[i];
        BYTE *code=(BYTE*)&next[i];
        code[0]=i?0xe8:0xe9;
        DWORD delta=(i?(DWORD)followRoute:(DWORD)route)-(DWORD)(sites[i]+5);
        memcpy(code+1,&delta,4);
    }
    int patched=0;
    BOOL ok=TRUE;
    for(int i=0;i<2;i++){
#ifdef MOCK
        if(i&&failSecond)break;
#endif
        if(!VirtualProtect(sites[i],8,PAGE_EXECUTE_READWRITE,&prot[i]))break;
        if(InterlockedCompareExchange64((volatile LONG64*)sites[i],next[i],old[i])==old[i])patched++;
        if(!FlushInstructionCache(GetCurrentProcess(),sites[i],8))ok=FALSE;
        if(!VirtualProtect(sites[i],8,prot[i],&tmp))ok=FALSE;
        if(!ok||patched!=i+1)break;
    }
    if(ok&&patched==2){
        InterlockedExchange(&ready,1);
        return "APPLIED Phase9B OrdersSix Go Here + on-foot Follow";
    }
    while(patched){
        int i=--patched;
        if(!VirtualProtect(sites[i],8,PAGE_EXECUTE_READWRITE,&tmp)){ok=FALSE;continue;}
        if(InterlockedCompareExchange64((volatile LONG64*)sites[i],old[i],next[i])!=next[i])ok=FALSE;
        if(!FlushInstructionCache(GetCurrentProcess(),sites[i],8))ok=FALSE;
        if(!VirtualProtect(sites[i],8,prot[i],&tmp))ok=FALSE;
    }
    return ok?"SKIPPED rolled back":"ERROR rollback or protection - exit game";
}
#ifndef MOCK
static const char *activate(void){
    BYTE *base=(BYTE*)GetModuleHandleW(NULL);
    if(base!=(BYTE*)0x400000||!moduleAt(NULL,ROOT L"ConflictGlobal.exe")||!baseline())
        return "SKIP host or Mission01 mismatch";
    if(GetModuleHandleW(L"CGSAdvanceCap3.asi")||!verified(base))return "SKIP conflicting site or signatures";
    if(!IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE)||
       !IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE_DOUBLE))return "SKIP CPU";
    roster=(volatile Roster*)0x71f5d8;
    give_one=(Order)0x421bb0;
    return install(base+0x224b0,base+0xd28d0);
}
static DWORD WINAPI initialize(void *module) {
    if(!moduleAt(NULL,ROOT L"ConflictGlobal.exe"))return 0;
    WCHAR path[MAX_PATH];
    DWORD n=GetModuleFileNameW((HMODULE)module,path,MAX_PATH);
    if (!n || n>=MAX_PATH-4) return 1;
    lstrcatW(path,L".log");
    logfile=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,
                       OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (logfile==INVALID_HANDLE_VALUE) return 1;
    note(activate());
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID reserved) {
    (void)reserved;
    if (reason==DLL_PROCESS_ATTACH) {
        HMODULE pinned;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)self,&pinned)) return FALSE;
        DisableThreadLibraryCalls(self);
        HANDLE worker=CreateThread(NULL,0,initialize,self,0,NULL);
        if (!worker) return FALSE;
        CloseHandle(worker);
    }
    return TRUE;
}
#endif
