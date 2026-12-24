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

#include <d3d9.h>
typedef DWORD (TC *Pass)(BYTE *);
typedef DWORD (TC *Tag)(BYTE *,DWORD,DWORD,DWORD,DWORD,DWORD);
static Pass nativePass;
static Tag nativeTag;
static DWORD tls=TLS_OUT_OF_INDEXES;
static volatile LONG active,busy,passes,tags,draws,skips,failed,duplicates;
static DWORD lastFrame;
static BOOL haveFrame;
static volatile LONG lastX,lastY,lastW,lastH,viewW,viewH,lastReason;
typedef struct {
    BYTE *widget,*tag;
    float left,top,width,height,y;
    unsigned visits;
} Scope;

static BOOL readmem(const void *p,void *dst,SIZE_T n){
    SIZE_T got=0;
    return p && ReadProcessMemory(GetCurrentProcess(),p,dst,n,&got) && got==n;
}
static BOOL capture(BYTE *ui,Scope *c){
    BYTE *p=NULL;
    BYTE data[0xf8];
    if(!readmem(ui+0x88,&p,4)||!readmem(p,data,sizeof data))return FALSE;
    DWORD vt,key,flags;
    memcpy(&vt,data,4);memcpy(&key,data+0x18,4);memcpy(&flags,data+0x20,4);
    if(vt!=0x6cc998 || key!=0x27edfb96 || (flags&0x108000)!=0x108000 || data[0x81]!=5)return FALSE;
    c->widget=p;memcpy(&c->tag,data+0xf4,4);
    memcpy(&c->left,data+0x24,4);memcpy(&c->top,data+0x28,4);
    memcpy(&c->width,data+0x2c,4);memcpy(&c->height,data+0x30,4);
    return c->tag!=NULL;
}
static DWORD TC tagPass(BYTE *self,DWORD a,DWORD b,DWORD d,DWORD e,DWORD f){
    if(active){
        Scope *c=TlsGetValue(tls);
        if(c && c->tag==self){
            float y;
            if(readmem(c->widget+0xc0,&y,4) && y>=0 && y<c->height){
                // The first native slot had the greatest Y during Phase 3.
                if(!c->visits || y>c->y)c->y=y;
                c->visits++;
                InterlockedIncrement(&tags);
            }
        }
    }
    return nativeTag(self,a,b,d,e,f);
}
static BOOL layout(const Scope *c,const D3DVIEWPORT9 *v,D3DRECT *r){
    if(!c->visits || v->X || v->Y || v->Width<640 || v->Height<360 ||
       v->Width>16384 || v->Height>16384)return FALSE;
    float w=c->width,h=c->height,x=c->left,y=c->top;
    if(!(w>40 && w<v->Width*0.28f && h>100 && h<=v->Height &&
         x>=v->Width*0.55f && x+w<=v->Width+1 && y>=0 && y+h<=v->Height+1 &&
         c->y>=0 && c->y<h))return FALSE;
    float pitch=h*(130.0f/675.0f);
    float top=y+c->y+pitch*0.10f;
    float bottom=top+pitch*0.8f;
    if(bottom>y+h+1 || bottom>v->Height)return FALSE;
    r->x1=(LONG)(x-w+0.5f);r->x2=(LONG)(x-w*0.10f+0.5f);
    r->y1=(LONG)(top+0.5f);r->y2=(LONG)(bottom+0.5f);
    return r->x1>=0 && r->x1<r->x2 && r->x2<x && r->y1<r->y2;
}
#ifndef MOCK
static BOOL device(IDirect3DDevice9 **out,DWORD *frame){
    DWORD g;
    IDirect3DDevice9Vtbl *vt;
    if(!readmem((void*)0x8de724,&g,4) || g<65536 || g>0xfff00000 ||
       !readmem((void*)(g+0x43848),frame,4)||!readmem((void*)(g+0x41d58),out,4)||
       !readmem(*out,&vt,4))return FALSE;
    IDirect3DDevice9Vtbl table;
    return readmem(vt,&table,sizeof table) && table.GetViewport && table.GetRenderTarget &&
        table.GetBackBuffer && table.Clear && table.Present;
}
#else
static BOOL device(IDirect3DDevice9 **out,DWORD *frame);
#endif

// No setters, retained COM objects, texture, shader or geometry buffers.
static LONG paint(const Scope *c){
    IDirect3DDevice9 *dev;
    DWORD frame;
    if(!device(&dev,&frame))return 1;
    if(haveFrame && lastFrame==frame)return 2;
    D3DVIEWPORT9 vp;
    if(FAILED(IDirect3DDevice9_GetViewport(dev,&vp)))return 3;
    viewW=vp.Width;viewH=vp.Height;
    D3DRECT rect;
    if(!layout(c,&vp,&rect))return 4;
    IDirect3DSurface9 *rt=NULL,*back=NULL,*extra=NULL;
    LONG why=5;
    if(FAILED(IDirect3DDevice9_GetRenderTarget(dev,0,&rt))||!rt)goto done;
    if(FAILED(IDirect3DDevice9_GetBackBuffer(dev,0,0,D3DBACKBUFFER_TYPE_MONO,&back))||
        !back || rt!=back)goto done;
    why=6;
    D3DSURFACE_DESC desc;
    if(FAILED(IDirect3DSurface9_GetDesc(rt,&desc)) || desc.Width!=vp.Width ||
       desc.Height!=vp.Height)goto done;
    why=7;
    for(DWORD i=1;i<4;i++){
        HRESULT hr=IDirect3DDevice9_GetRenderTarget(dev,i,&extra);
        if(extra || (hr!=D3DERR_NOTFOUND && hr!=D3DERR_INVALIDCALL && FAILED(hr)))goto done;
    }
    lastX=rect.x1;lastY=rect.y1;lastW=rect.x2-rect.x1;lastH=rect.y2-rect.y1;
    lastFrame=frame;haveFrame=TRUE;
    why=FAILED(IDirect3DDevice9_Clear(dev,1,&rect,D3DCLEAR_TARGET,0xff00d7ef,1.0f,0))?8:0;
done:
    if(extra)IDirect3DSurface9_Release(extra);
    if(back)IDirect3DSurface9_Release(back);
    if(rt)IDirect3DSurface9_Release(rt);
    return why;
}
static DWORD TC groupPass(BYTE *self){
    if(!active || InterlockedCompareExchange(&busy,1,0))return nativePass(self);
    Scope c={0};
    InterlockedIncrement(&passes);
    BOOL valid=capture(self,&c) && TlsSetValue(tls,&c);
    DWORD result=nativePass(self);
    if(valid)TlsSetValue(tls,NULL);
    LONG why=valid?(c.visits?paint(&c):10):9;
    if(!why)InterlockedIncrement(&draws);
    else if(why==2)InterlockedIncrement(&duplicates);
    else if(why==8)InterlockedIncrement(&failed);
    else InterlockedIncrement(&skips);
    lastReason=why;
    InterlockedExchange(&busy,0);
    return result;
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
        info.Protect!=PAGE_READONLY) return "SKIP table page";
    const struct {DWORD addr;const char *bytes;} sig[]={
        {0x59eba0,"\x83\xec\x28\x53\x8b\xd9\x8b\x43"},
        {0x5a6640,"\x83\xec\x28\x53\x55\xe9\xfb\x2f"},
        {0x53b618,"\x56\x8b\xf1\x8b\x86\x58\x1d\x04"},
        {0x539876,"\xff\x81\x48\x38\x04\x00\x83\xb9"}
    };
    BYTE data[8];
    for(unsigned i=0;i<sizeof sig/sizeof *sig;i++)
        if(!readmem((void*)sig[i].addr,data,8)||memcmp(data,sig[i].bytes,8))return "SKIP signatures";
    nativePass=(Pass)0x59eba0;nativeTag=(Tag)0x5a6640;
    Change changes[]={
        {(void**)0x6cccbc,(void*)nativePass,(void*)groupPass},
        {(void**)0x6cc978,(void*)nativeTag,(void*)tagPass}
    };
    tls=TlsAlloc();
    if(tls==TLS_OUT_OF_INDEXES)return "SKIP TLS";
    if(!install(changes,2)){TlsFree(tls);return "SKIP slots";}
    InterlockedExchange(&active,1);
    return "ACTIVE v1 cyan HUD test";
}
static DWORD WINAPI worker(void *module){
    WCHAR path[MAX_PATH];DWORD n=GetModuleFileNameW(module,path,MAX_PATH);
    if(!n||n>=MAX_PATH-4)return 1;
    lstrcatW(path,L".log");
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return 1;
    LARGE_INTEGER size;
    if(!GetFileSizeEx(file,&size)||size.QuadPart>4194304){CloseHandle(file);return 1;}
    Sleep(1200);
    const char *reason=start();
    DWORD done;
    char line[384];
    int k=snprintf(line,sizeof line,"\r\nPID %lu %s\r\n",GetCurrentProcessId(),reason);
    if(k>0)WriteFile(file,line,(DWORD)k,&done,NULL);
    for(int i=0;active && i<1800;i++){
        Sleep(2000);
        k=snprintf(line,sizeof line,"pass=%ld tag=%ld drawn=%ld skipped=%ld duplicate=%ld failed=%ld last=%ld viewport=%ldx%ld rect=%ld,%ld %ldx%ld\r\n",
            InterlockedExchange(&passes,0),InterlockedExchange(&tags,0),InterlockedExchange(&draws,0),
            InterlockedExchange(&skips,0),InterlockedExchange(&duplicates,0),InterlockedExchange(&failed,0),
            lastReason,viewW,viewH,lastX,lastY,lastW,lastH);
        if(k<=0||(size_t)k>=sizeof line||!WriteFile(file,line,(DWORD)k,&done,NULL))break;
    }
    CloseHandle(file);return 0;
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
