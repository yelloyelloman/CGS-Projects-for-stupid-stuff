#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <string.h>

_Static_assert(sizeof(void *) == 4, "Build for Win32 x86");
static const BYTE identity[32] = {
    0xb2,0x31,0xc9,0x1b,0x87,0xbe,0x14,0x51,0x60,0xd9,0xe0,0x6b,0xf8,0xc8,0x89,0x32,
    0x9c,0x2a,0x1f,0x6a,0xd3,0xca,0x35,0x23,0x4d,0xf8,0x9a,0x45,0x4b,0x28,0xb8,0xbd
};

static BOOL matches_file(const WCHAR *path) {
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
        match = memcmp(digest,identity,sizeof digest) == 0;
done:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(f);
    return match;
}

#include <stdint.h>
#include <stdio.h>
#include <math.h>
#define TC __attribute__((thiscall))
typedef DWORD (TC *Owner)(BYTE*);
typedef DWORD (TC *Alt)(BYTE*,DWORD);
typedef DWORD (TC *List)(BYTE*,DWORD,DWORD,DWORD,DWORD,DWORD);
typedef DWORD (TC *Row)(BYTE*,DWORD);
static Owner owner;
static Alt alternate;
static List list;
static Row row;
static volatile LONG enabled,lock,drops;
static DWORD tls=TLS_OUT_OF_INDEXES;
typedef struct {BYTE *widget; DWORD kind;} Context;
typedef struct {
    DWORD normal,alt,lists,matched[3],rows,accepted,mask,invalid;
    DWORD sampled,frame,unique,repeated,thread,threadChanges;
    DWORD count,flags,mode,bits,pass,caller,geo;
    float rect[4],args[4],xy[5][2];
} Stats;
static Stats s;
static DWORD lastThread,lastFrame;
static int haveFrame;

static BOOL readmem(const void *ptr,void *dst,SIZE_T n) {
    SIZE_T got=0;
    return ptr && ReadProcessMemory(GetCurrentProcess(),ptr,dst,n,&got) && got==n;
}
static DWORD get32(const BYTE *p) {DWORD v; memcpy(&v,p,4); return v;}
#ifndef MOCK
static BOOL counter(DWORD *v) {
    DWORD p;
    return readmem((void*)0x8de724,&p,4) && p>=0x10000 && p<0xfff00000 &&
        readmem((void*)(p+0x43848),v,4);
}
#else
static DWORD tick;
static BOOL counter(DWORD *v){*v=tick;return TRUE;}
#endif
static BOOL enter(void) {
    if (!InterlockedCompareExchange(&lock,1,0)) return TRUE;
    InterlockedIncrement(&drops); return FALSE;
}
static void leave(void){InterlockedExchange(&lock,0);}
static void begin(Context *c,BYTE *self,DWORD kind) {
    c->widget=NULL; c->kind=kind;
    readmem(self+0x88,&c->widget,4);
    if(enter()){
        if(kind==1) s.normal++; else s.alt++;
        leave();
    }
}
static DWORD TC observeOwner(BYTE *self) {
    if(!enabled) return owner(self);
    Context c; void *prev=TlsGetValue(tls);
    begin(&c,self,1);
    if(!TlsSetValue(tls,&c)) return owner(self);
    DWORD r=owner(self);
    TlsSetValue(tls,prev);
    return r;
}
static DWORD TC observeAlt(BYTE *self,DWORD arg) {
    if(!enabled) return alternate(self,arg);
    Context c; void *prev=TlsGetValue(tls);
    begin(&c,self,2);
    if(!TlsSetValue(tls,&c)) return alternate(self,arg);
    DWORD r=alternate(self,arg);
    TlsSetValue(tls,prev);
    return r;
}
static DWORD TC observeList(BYTE *self,DWORD x,DWORD y,DWORD w,DWORD h,DWORD pass) {
    DWORD caller=(DWORD)(uintptr_t)__builtin_return_address(0);
    if(enabled && enter()){
        Context *ctx=TlsGetValue(tls);
        DWORD kind=ctx && ctx->widget==self ? ctx->kind:0;
        DWORD tid=GetCurrentThreadId(),frame;
        if(lastThread && tid!=lastThread) s.threadChanges++;
        s.thread=lastThread=tid;
        s.matched[kind]++;
        if(counter(&frame)){
            if(haveFrame && lastFrame==frame) s.repeated++;
            else s.unique++;
            s.frame=lastFrame=frame; haveFrame=1;
        } else s.invalid++;
        if(!s.lists){
            BYTE data[0x82];
            if(readmem(self,data,sizeof data)){
                s.sampled=1; s.count=data[0x81]; s.flags=get32(data+0x20);
                s.mode=data[0x3c];s.bits=data[0x3d];
                memcpy(s.rect,data+0x24,16);
                DWORD a[]={x,y,w,h};memcpy(s.args,a,16);
                s.pass=pass&255;s.caller=caller;
            }else s.invalid++;
        }
        s.lists++;
        leave();
    }
    return list(self,x,y,w,h,pass);
}
static DWORD TC observeRow(BYTE *self,DWORD i) {
    DWORD r=row(self,i);
    if(enabled && enter()){
        s.rows++;
        if(i>=5) s.invalid++;
        else if(r){
            DWORD bit=1u<<i;
            s.accepted++;s.mask|=bit;
            if(!(s.geo&bit)){
                if(readmem(self+0xbc,s.xy[i],8)) s.geo|=bit;
                else s.invalid++;
            }
        }
        leave();
    }
    return r;
}
static float safe(float v){return isfinite(v)&&fabsf(v)<100000.0f?v:-999999.0f;}
static int format(char *buf,size_t n,const Stats *a,DWORD ms,DWORD frames,LONG lost) {
#define F4(v) safe(v[0]),safe(v[1]),safe(v[2]),safe(v[3])
#define XY(i) safe(a->xy[i][0]),safe(a->xy[i][1])
    return snprintf(buf,n,"ms=%lu presents=%lu owner=%lu alt=%lu list=%lu via=%lu/%lu/other%lu "
        "distinct=%lu repeat=%lu rows=%lu ok=%lu mask=%02lx tid=%lu switches=%lu lost=%ld bad=%lu "
        "sample=%lu count=%lu flags=%08lx mode=%lu bits=%lu pass=%lu return=%08lx "
        "local=(%.2f,%.2f,%.2f,%.2f) args=(%.2f,%.2f,%.2f,%.2f) "
        "geomask=%02lx xy=(%.2f,%.2f)(%.2f,%.2f)(%.2f,%.2f)(%.2f,%.2f)(%.2f,%.2f)\r\n",
        ms,frames,a->normal,a->alt,a->lists,a->matched[1],a->matched[2],a->matched[0],
        a->unique,a->repeated,a->rows,a->accepted,a->mask,a->thread,a->threadChanges,lost,a->invalid,
        a->sampled,a->count,a->flags,a->mode,a->bits,a->pass,a->caller,
        F4(a->rect),F4(a->args),a->geo,XY(0),XY(1),XY(2),XY(3),XY(4));
}
typedef struct {void *volatile *slot; void *from,*to;} Change;
static BOOL install(Change *set,int count) {
    DWORD old,unused;
    BYTE *page=(BYTE*)((uintptr_t)set[0].slot&~(uintptr_t)4095);
    for(int i=0;i<count;i++){
        if(((uintptr_t)set[i].slot & 3) || ((uintptr_t)set[i].slot & ~(uintptr_t)4095)!=(uintptr_t)page ||
            *set[i].slot!=set[i].from) return FALSE;
    }
    if(!VirtualProtect(page,4096,PAGE_READWRITE,&old)) return FALSE;
    int i=0;
    for(;i<count;i++)
        if(InterlockedCompareExchangePointer(set[i].slot,set[i].to,set[i].from)!=set[i].from) break;
    if(i==count && VirtualProtect(page,4096,old,&unused)) return TRUE;
    while(i>0){
        --i;
        InterlockedCompareExchangePointer(set[i].slot,set[i].from,set[i].to);
    }
    VirtualProtect(page,4096,old,&unused);
    return FALSE;
}

#ifndef MOCK
static const char *start(void){
    WCHAR exe[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,exe,MAX_PATH);
    if(!n || n>=MAX_PATH || lstrcmpiW(exe,L"D:\\Games\\CGSMPS\\Conflict Global Terror\\ConflictGlobal.exe") ||
       GetModuleHandleW(NULL)!=(HMODULE)0x400000 || !matches_file(exe)) return "SKIP host";
    MEMORY_BASIC_INFORMATION info;
    if(!VirtualQuery((void*)0x6cc000,&info,sizeof info)||info.AllocationBase!=(void*)0x400000||
        info.Type!=MEM_IMAGE || info.State!=MEM_COMMIT ||
        (info.Protect!=PAGE_READONLY && info.Protect!=PAGE_READWRITE)) return "SKIP table page";
    const struct {DWORD addr;const char *bytes;} sig[]={
        {0x4f7ba0,"\x56\x57\x6a\x00\x8b\xf9\xe8\xb5"},
        {0x59f500,"\x53\x8b\x5c\x24\x08\x56\x8b\xf1"},
        {0x4f6970,"\xa1\xbc\x6d\x78\x00\x53\x56\x57"},
        {0x503720,"\xa1\x90\xf5\x71\x00\x83\xec\x14"},
        {0x539876,"\xff\x81\x48\x38\x04\x00\x83\xb9"}
    };
    BYTE data[8];
    for(unsigned i=0;i<sizeof sig/sizeof *sig;i++)
        if(!readmem((void*)sig[i].addr,data,8)||memcmp(data,sig[i].bytes,8)) return "SKIP signature";
    owner=(Owner)0x4f7ba0;alternate=(Alt)0x59f500;list=(List)0x4f6970;row=(Row)0x503720;
    Change set[]={
        {(void**)0x6cccb4,(void*)owner,(void*)observeOwner},
        {(void**)0x6cccb8,(void*)alternate,(void*)observeAlt},
        {(void**)0x6cc9e8,(void*)list,(void*)observeList},
        {(void**)0x6cca10,(void*)row,(void*)observeRow}
    };
    tls=TlsAlloc();
    if(tls==TLS_OUT_OF_INDEXES) return "SKIP TLS";
    if(!install(set,4)){TlsFree(tls);return "SKIP slot or protection";}
    InterlockedExchange(&enabled,1);
    return "ACTIVE HUD probe v1, no drawing. presents=4294967295 means unavailable";
}
static DWORD WINAPI worker(void *module) {
    WCHAR path[MAX_PATH]; DWORD n=GetModuleFileNameW(module,path,MAX_PATH);
    if(!n || n>=MAX_PATH-4)return 1;
    lstrcatW(path,L".log");
    HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return 1;
    LARGE_INTEGER len;
    if(!GetFileSizeEx(f,&len)||len.QuadPart>8*1024*1024){CloseHandle(f);return 1;}
    char line[1024];DWORD done;
    const char *result=start();
    SYSTEMTIME t;GetLocalTime(&t);
    int k=snprintf(line,sizeof line,"\r\n%04u-%02u-%02u %02u:%02u:%02u PID=%lu %s\r\n",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId(),result);
    if(k>0)WriteFile(f,line,(DWORD)k,&done,NULL);
    DWORD prev=0,then=GetTickCount();BOOL valid=enabled && counter(&prev);
    for(int i=0;enabled && i<3600;i++){
        Sleep(1000);
        if(!enter())continue;
        Stats a=s;memset(&s,0,sizeof s);
        DWORD now=GetTickCount(),v=0;
        BOOL ok=counter(&v);
        leave();
        k=format(line,sizeof line,&a,now-then,valid&&ok?v-prev:MAXDWORD,InterlockedExchange(&drops,0));
        then=now;prev=v;valid=ok;
        if(k<=0||(size_t)k>=sizeof line||!WriteFile(f,line,(DWORD)k,&done,NULL)||done!=(DWORD)k)break;
    }
    InterlockedExchange(&enabled,0);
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
