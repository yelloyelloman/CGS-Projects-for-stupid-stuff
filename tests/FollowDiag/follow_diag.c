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
static const BYTE dllHash[]={0xC9,0xD1,0x5A,0xB1,0x39,0xEB,0xD0,0x5F,0x9A,0xDA,0x33,0x6D,0x37,0x1A,0x26,0xDE,0x80,0x51,0x59,0xEF,0xE1,0xC5,0xB5,0x7F,0x16,0x50,0xEB,0xFB,0x5E,0x0D,0xE9,0xE6};
static BOOL baseline(void){
    return matches_digest(ROOT L"ConflictGlobal.exe",identity) &&
        matches_digest(ROOT L"mission01.dat",missionHash) &&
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


typedef struct {float x,y,z;} Vec;
typedef struct {
    DWORD state,sub,flags,transform;
    int owner;
    BOOL vehicle;
    float hp;
    Vec a,b,pos;
} Unit;
typedef struct {
    Unit unit[6];
    int slots[4],leader;
    unsigned follow,owned,registered,pending;
} Sample;

// Index -1 denotes an empty pointer, -2 an object outside this roster.
// Only the six validated addresses can be followed. No raw address in the log.
static int member(const DWORD p[6],DWORD address){
    if(!address)return -1;
    for(int i=0;i<6;i++)if(p[i]==address)return i;
    return -2;
}
static int label(int i){return i<0?i:(int)ids[i];}
static const char *snapshot(const Globals *g,Sample *s){
    *s=(Sample){0};
    if(g->mode || g->count!=1 || g->side)return "single-player context";
    DWORD player,leader,table,head,vt,ownedBy;
    BYTE dim[2];
    if(!GET(g->ui,0,vt)||vt!=0x6ccc68||!GET(g->ui,0x7c,player)||
       !GET(player,0,vt)||vt!=0x6c3fa4||!GET(player,0x448,leader)||!leader||
       !GET(leader,0x3a0,ownedBy)||ownedBy!=player)return "player or leader";
    if(!GET(g->manager,0x10,dim)||!dim[0]||dim[1]<2||
       !GET(g->manager,4,table)||!GET(table,4,head))return "side list";
    DWORD p[6]={0},cursor=head,slots[4],again[4];
    for(unsigned n=0;cursor && n<64;n++){
        BYTE header[0x34];
        if(!GET(cursor,0,header))return "list unreadable";
        int i=indexOf(word(header+8));
        if(i>=0){
            if(p[i]||word(header)!=0x6ca098||header[0x15])return "duplicate or invalid unit";
            p[i]=cursor;
        }
        cursor=word(header+0x18);
    }
    s->leader=member(p,leader);
    if(cursor||s->leader<0||!GET(leader,0x6e8,slots))return "list or slots";
    for(int j=0;j<4;j++){
        int i=s->slots[j]=member(p,slots[j]);
        if(i>=0)s->registered|=1u<<i;
    }
    for(int i=0;i<6;i++){
        BYTE raw[0x78c],object[0x110];
        if(!p[i]||!GET(p[i],0,raw)||word(raw)!=0x6ca098||word(raw+8)!=ids[i]||
           raw[0x15]||!GET(word(raw+0x30),0,object))return "roster incomplete or changed";
        Unit *a=&s->unit[i];
        a->state=word(raw+0x360);a->sub=word(raw+0x364);
        a->flags=word(raw+0x5e0);a->vehicle=word(raw+0x788)!=0;
        a->owner=member(p,word(raw+0x6c8));
        memcpy(&a->hp,raw+0x13c,4);
        memcpy(&a->a,raw+0x28c,12);memcpy(&a->b,raw+0x298,12);
        // Mirror 004C3B36..004C3B88. Keep the selector in the log for validation.
        a->transform=word(object+0xc8)&0x3c0;
        memcpy(&a->pos,object+(a->transform?0x60:0x104),12);
        if(a->state==2)s->follow|=1u<<i;
        if(a->owner==s->leader)s->owned|=1u<<i;
        if(a->flags&0x80000)s->pending|=1u<<i;
    }
    DWORD current;
    if(!GET(leader,0x6e8,again)||memcmp(again,slots,sizeof slots)||
       !GET(player,0x448,current)||leader!=current||
       !GET(leader,0x3a0,current)||player!=current||
       !GET(table,4,current)||head!=current)return "transition";
    return NULL;
}

static unsigned missing(const Sample *s){
    return s->follow&s->owned&~s->registered&~(1u<<s->leader);
}
static BOOL changed(const Sample *s,const Sample *old){
    if(s->leader!=old->leader||s->pending!=old->pending||
       memcmp(s->slots,old->slots,sizeof s->slots))return TRUE;
    for(int i=0;i<6;i++){
        const Unit *a=&s->unit[i],*b=&old->unit[i];
        if(a->owner!=b->owner||a->state!=b->state||a->sub!=b->sub||
           a->vehicle!=b->vehicle||a->transform!=b->transform)return TRUE;
    }
    return FALSE;
}
static BOOL due(const Sample *s,const Sample *old,DWORD elapsed){
    return !old||changed(s,old)||elapsed>=((s->follow||s->owned||s->pending)?500u:2000u);
}
static double safe(float f){return isfinite(f)&&fabsf(f)<1e9f?f:NAN;}
#define XYZ(v) safe((v).x),safe((v).y),safe((v).z)
static int format(char *buf,int cap,DWORD time,const Sample *s){
    int n=snprintf(buf,cap,"t=%lu leader=%d slots=%d,%d,%d,%d follow=%02X owner=%02X registered=%02X missing=%02X pending=%02X\r\n",
        time,label(s->leader),label(s->slots[0]),label(s->slots[1]),label(s->slots[2]),label(s->slots[3]),
        s->follow,s->owned,s->registered,missing(s),s->pending);
    if(n<0||n>=cap)return 0;
    for(int i=0;i<6;i++){
        const Unit *a=&s->unit[i];
        int k=snprintf(buf+n,cap-n,
            " id=%lu owner=%d state=%lu sub=%lu bit=%d flags=%08lX hp=%.1f vehicle=%d xf=%lX"
            " pos=%.2f,%.2f,%.2f v28c=%.2f,%.2f,%.2f v298=%.2f,%.2f,%.2f\r\n",
            ids[i],label(a->owner),a->state,a->sub,!!(a->flags&0x80000),a->flags,safe(a->hp),
            a->vehicle,a->transform,XYZ(a->pos),XYZ(a->a),XYZ(a->b));
        if(k<=0||k>=cap-n)return 0;
        n+=k;
    }
    return n;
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

#ifndef MOCK
static const char *collect(Sample *s){
    Globals g={0};
    if(!mission())return "waiting for Mission01";
    if(!GET(0x72fbc4,0,g.count)||!GET(0x72fb9c,0,g.ui)||!GET(0x8de7c0,0,g.manager)||
       !GET(0x71849c,0,g.side)||!GET(0x6ea200,0,g.mode))return "globals";
    const char *why=snapshot(&g,s);
    if(why)return why;
    DWORD ui,manager,count,mode;
    BYTE sideFlag;
    if(!GET(0x72fb9c,0,ui)||ui!=g.ui||!GET(0x8de7c0,0,manager)||manager!=g.manager||
       !GET(0x72fbc4,0,count)||count!=1||!GET(0x6ea200,0,mode)||mode||
       !GET(0x71849c,0,sideFlag)||sideFlag||!mission())return "context changed";
    return NULL;
}
static BOOL emit(HANDLE f,const char *data,int size){
    DWORD n;
    return size>0&&WriteFile(f,data,(DWORD)size,&n,NULL)&&n==(DWORD)size;
}
static DWORD WINAPI worker(void *module){
    if(GetModuleHandleW(NULL)!=(HMODULE)0x400000||!moduleAt(NULL,ROOT L"ConflictGlobal.exe"))return 0;
    WCHAR path[MAX_PATH];
    DWORD len=GetModuleFileNameW(module,path,MAX_PATH);
    if(!len||len>=MAX_PATH-4)return 1;
    lstrcatW(path,L".log");
    HANDLE f=CreateFileW(path,FILE_APPEND_DATA|FILE_READ_ATTRIBUTES,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return 1;
    LARGE_INTEGER bytes;
    const LONGLONG limit=16*1024*1024;
    if(!GetFileSizeEx(f,&bytes)||bytes.QuadPart>limit-4096)goto stop;
    Sleep(1200);
    if(!baseline()){
        const char msg[]="SKIP host or Mission01 digest mismatch\r\n";
        emit(f,msg,sizeof msg-1);goto stop;
    }
    char buf[3072];
    int n=snprintf(buf,sizeof buf,"\r\nACTIVE Phase9A PID=%lu t=%lu ids=0,1,2,3,364,365 bit=0x80000 -1=none -2=outside\r\n",
        GetCurrentProcessId(),GetTickCount());
    if(!emit(f,buf,n))goto stop;
    bytes.QuadPart+=n;
    Sample old={0},current;
    DWORD last=0;
    BOOL valid=FALSE;
    const char *reason=NULL;
    for(;;){
        DWORD now=GetTickCount();
        const char *why=collect(&current);
        n=0;
        if(why){
            if(!reason||strcmp(why,reason)||now-last>=30000){
                n=snprintf(buf,sizeof buf,"t=%lu WAIT %s\r\n",now,why);
                reason=why;
            }
            valid=FALSE;
        }else if(due(&current,valid?&old:NULL,now-last)){
            n=format(buf,sizeof buf,now,&current);
            if(!n)break;
            old=current;valid=TRUE;reason=NULL;
        }
        if(n){
            if(bytes.QuadPart+n+100>limit){
                const char full[]="STOP 16 MiB log cap\r\n";
                emit(f,full,sizeof full-1);break;
            }
            if(!emit(f,buf,n))break;
            bytes.QuadPart+=n;last=now;
        }
        Sleep(why?300:100);
    }
stop:
    CloseHandle(f);return 0;
}
BOOL WINAPI DllMain(HINSTANCE self,DWORD why,LPVOID reserved){
    (void)reserved;
    if(why==DLL_PROCESS_ATTACH){
        HMODULE pinned;
        DisableThreadLibraryCalls(self);
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            (LPCWSTR)self,&pinned))return FALSE;
        HANDLE h=CreateThread(NULL,0,worker,self,0,NULL);
        if(!h)return FALSE;
        CloseHandle(h);
    }
    return TRUE;
}

#endif
