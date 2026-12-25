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
#define TC __attribute__((thiscall))

#include <d3d9.h>
typedef DWORD (TC *Pass)(BYTE *);

typedef DWORD (TC *Event)(BYTE *,DWORD,BYTE *);
static Pass originalPass=(Pass)0x59daa0;
static Event originalEvent=(Event)0x517240;
static volatile LONG active,busy,renderDisabled;
static BOOL readmem(const void *p,void *dst,SIZE_T n){
    SIZE_T got=0;
    return p && ReadProcessMemory(GetCurrentProcess(),p,dst,n,&got) && got==n;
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
        table.GetBackBuffer && table.CreateTexture && table.SetSamplerState && table.CreateStateBlock && table.DrawPrimitiveUP && table.Present;
}
#endif
#include "art.h"

static LONG renderMenu(IDirect3DDevice9 *dev,DWORD width,DWORD height,int size){
    IDirect3DStateBlock9 *state=NULL;
    if(!compose(width,height,size))return 11;
    if(!upload(dev))return 17;
    if(FAILED(IDirect3DDevice9_CreateStateBlock(dev,D3DSBT_ALL,&state)) || !state)return 12;
    LONG status=13;
    if(FAILED(IDirect3DStateBlock9_Capture(state)))goto releaseState;
    status=14;
#define TRY(expr) do{if(FAILED(expr))goto restore;}while(0)
    TRY(IDirect3DDevice9_SetVertexShader(dev,NULL));
    TRY(IDirect3DDevice9_SetPixelShader(dev,NULL));
    TRY(IDirect3DDevice9_SetFVF(dev,D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1));

    static const DWORD settings[][2]={
        {D3DRS_ZENABLE,FALSE},{D3DRS_ZWRITEENABLE,FALSE},{D3DRS_STENCILENABLE,FALSE},
        {D3DRS_ALPHATESTENABLE,FALSE},{D3DRS_LIGHTING,FALSE},{D3DRS_FOGENABLE,FALSE},
        {D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_FILLMODE,D3DFILL_SOLID},
        {D3DRS_SHADEMODE,D3DSHADE_GOURAUD},{D3DRS_CLIPPLANEENABLE,0},
        {D3DRS_SCISSORTESTENABLE,FALSE},{D3DRS_ALPHABLENDENABLE,TRUE},
        {D3DRS_SEPARATEALPHABLENDENABLE,FALSE},{D3DRS_BLENDOP,D3DBLENDOP_ADD},
        {D3DRS_SRCBLEND,D3DBLEND_SRCALPHA},{D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA},
        {D3DRS_COLORWRITEENABLE,D3DCOLORWRITEENABLE_RED|D3DCOLORWRITEENABLE_GREEN|D3DCOLORWRITEENABLE_BLUE},
        {D3DRS_SRGBWRITEENABLE,FALSE}
    };
    for(unsigned i=0;i<sizeof settings/sizeof *settings;i++)
        TRY(IDirect3DDevice9_SetRenderState(dev,(D3DRENDERSTATETYPE)settings[i][0],settings[i][1]));
    static const DWORD stages[][2]={
        {D3DTSS_COLOROP,D3DTOP_MODULATE},{D3DTSS_COLORARG1,D3DTA_TEXTURE},{D3DTSS_COLORARG2,D3DTA_DIFFUSE},
        {D3DTSS_ALPHAOP,D3DTOP_MODULATE},{D3DTSS_ALPHAARG1,D3DTA_TEXTURE},{D3DTSS_ALPHAARG2,D3DTA_DIFFUSE},
        {D3DTSS_TEXCOORDINDEX,0},{D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE},{D3DTSS_RESULTARG,D3DTA_CURRENT}
    };
    for(unsigned i=0;i<sizeof stages/sizeof *stages;i++)
        TRY(IDirect3DDevice9_SetTextureStageState(dev,0,(D3DTEXTURESTAGESTATETYPE)stages[i][0],stages[i][1]));
    TRY(IDirect3DDevice9_SetTextureStageState(dev,1,D3DTSS_COLOROP,D3DTOP_DISABLE));
    TRY(IDirect3DDevice9_SetSamplerState(dev,0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR));
    TRY(IDirect3DDevice9_SetSamplerState(dev,0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR));
    TRY(IDirect3DDevice9_SetSamplerState(dev,0,D3DSAMP_MIPFILTER,D3DTEXF_NONE));
    TRY(IDirect3DDevice9_SetSamplerState(dev,0,D3DSAMP_SRGBTEXTURE,FALSE));
    TRY(IDirect3DDevice9_SetTexture(dev,0,NULL));
    TRY(IDirect3DDevice9_SetTextureStageState(dev,0,D3DTSS_COLOROP,D3DTOP_SELECTARG2));
    TRY(IDirect3DDevice9_SetTextureStageState(dev,0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG2));
    TRY(IDirect3DDevice9_DrawPrimitiveUP(dev,D3DPT_TRIANGLELIST,bars/3,verts,sizeof(Vertex)));
    TRY(IDirect3DDevice9_SetTextureStageState(dev,0,D3DTSS_COLOROP,D3DTOP_MODULATE));
    TRY(IDirect3DDevice9_SetTextureStageState(dev,0,D3DTSS_ALPHAOP,D3DTOP_MODULATE));
    TRY(IDirect3DDevice9_SetTexture(dev,0,(IDirect3DBaseTexture9*)atlas[0]));
    TRY(IDirect3DDevice9_DrawPrimitiveUP(dev,D3DPT_TRIANGLELIST,(letters-bars)/3,verts+bars,sizeof(Vertex)));
    TRY(IDirect3DDevice9_SetTexture(dev,0,(IDirect3DBaseTexture9*)atlas[1]));
    TRY(IDirect3DDevice9_DrawPrimitiveUP(dev,D3DPT_TRIANGLELIST,(used-letters)/3,verts+letters,sizeof(Vertex)));
    status=0;
restore:
    if(FAILED(IDirect3DStateBlock9_Apply(state))){
        status=15;
        InterlockedExchange(&renderDisabled,1);
    }
releaseState:
    IDirect3DStateBlock9_Release(state);
    return status;
#undef TRY
}


typedef struct { DWORD screen,tick;int size;BOOL modal,armed,guard,chosen;unsigned keys; } Picker;
static Picker picker;
static HANDLE logFile=INVALID_HANDLE_VALUE;
static LONG messages;
static void record(const char *text,DWORD value){
    if(logFile==INVALID_HANDLE_VALUE||InterlockedIncrement(&messages)>128)return;
    char line[192];DWORD done;
    int n=snprintf(line,sizeof line,"%lu PID=%lu %s %lu\r\n",GetTickCount(),GetCurrentProcessId(),text,value);
    if(n>0&&n<(int)sizeof line)WriteFile(logFile,line,n,&done,NULL);
}
#include "storage.h"

enum {LEFT=1,RIGHT=2,ACCEPT=4,CLICK=8};
static void input(Picker *p,DWORD now,unsigned keys,int hit,BOOL focus){
    if(!focus){p->armed=FALSE;p->keys=keys;return;}
    if(!p->armed){
        if(!keys&&now-p->tick>=250){p->armed=TRUE;p->keys=0;}
        return;
    }
    unsigned edge=keys&~p->keys;
    p->keys=keys;
    if(!p->modal){
        if(!keys&&now-p->tick>350)p->guard=FALSE;
        return;
    }
    int before=p->size;
    if((edge&CLICK)&&hit>=4&&hit<=6)p->size=hit;
    else if((edge&LEFT)||((edge&CLICK)&&hit==-1))p->size=p->size==4?6:p->size-1;
    else if((edge&RIGHT)||((edge&CLICK)&&hit==-2))p->size=p->size==6?4:p->size+1;
    else if(((edge&ACCEPT)||((edge&CLICK)&&hit==-3))&&supported(p->size)){
        p->modal=FALSE;p->guard=TRUE;p->chosen=TRUE;p->tick=now;
        record("Pending difficulty, squad",p->size);
    }
    if(before!=p->size)record("Selected size",p->size);
}
static int hitAt(float x,float y){
    if(y>=157&&y<=186&&x>=146&&x<=494)return x<320?-1:-2;
    if(y>=198&&y<=237&&x>=218&&x<422)return 4+(int)((x-218)/68);
    if(y>=268&&y<=297&&x>=146&&x<=494)return -3;
    return 0;
}
static DWORD TC onEvent(BYTE *self,DWORD event,BYTE *sender){
    if(active&&!renderDisabled){
        if(event==0x15){
            DWORD prev=0;
            if(sender)readmem(sender,&prev,4);
            // 0059923E passes the previous screen. Only enter from Select Game.
            BOOL open=prev==0x6ceb08;
            picker=(Picker){.screen=(DWORD)self,.size=installed,.modal=open,.tick=GetTickCount()};
            record("Difficulty entry previous vtable",prev);
        }else if(picker.screen==(DWORD)self){
            if(event==0x16||event==0x1b||event==5){
                record("Leave",event);picker=(Picker){0};
            }else if(event==4&&(picker.modal||picker.guard)){
                record("Suppressed difficulty selection",event);
                return 1;
            }else if(event==4&&picker.chosen&&sender){
                DWORD id=0;
                if(readmem(sender+0x14,&id,sizeof id)&&
                   (id==0x687fa87a||id==0xabde8776||id==0x9ea41c23||id==0x0eddfdb4)){
                    picker.chosen=FALSE;
                    selectCampaign(picker.size);
                }else record("Unknown difficulty control",id);
            }
        }
    }
    return originalEvent(self,event,sender);
}

#ifndef MOCK
static BOOL held(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
static void poll(DWORD width,DWORD height){
    HWND w=GetForegroundWindow();
    DWORD pid=0;
    GetWindowThreadProcessId(w,&pid);
    unsigned keys=(held(VK_LEFT)?LEFT:0)|(held(VK_RIGHT)?RIGHT:0)|
        (held(VK_RETURN)?ACCEPT:0)|(held(VK_LBUTTON)?CLICK:0);
    POINT pt;RECT r;
    int hit=0;
    if((keys&CLICK)&&GetCursorPos(&pt)&&ScreenToClient(w,&pt)&&GetClientRect(w,&r)&&r.right>0&&r.bottom>0){
        hit=hitAt(((float)pt.x*width/r.right-ox)/scale,((float)pt.y*height/r.bottom-oy)/scale);
    }
    input(&picker,GetTickCount(),keys,hit,pid==GetCurrentProcessId());
}
static LONG paint(void){
    IDirect3DDevice9 *dev;
    DWORD frame;
    if(!device(&dev,&frame))return 1;
    D3DVIEWPORT9 vp;
    if(FAILED(IDirect3DDevice9_GetViewport(dev,&vp))||vp.X||vp.Y)return 3;
    if(!picker.modal){poll(vp.Width,vp.Height);return 0;}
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
    why=renderMenu(dev,vp.Width,vp.Height,picker.size);
    if(!why)poll(vp.Width,vp.Height);
done:
    if(extra)IDirect3DSurface9_Release(extra);
    if(back)IDirect3DSurface9_Release(back);
    if(rt)IDirect3DSurface9_Release(rt);
    return why;
}
#else
static LONG paint(void);
#endif
static DWORD TC onPass(BYTE *self){
    DWORD result=originalPass(self);
    if(!active||renderDisabled||picker.screen!=(DWORD)self||(!picker.modal&&!picker.guard)||
        InterlockedCompareExchange(&busy,1,0))return result;
    LONG status=paint();
    if(status){
        record("Draw failure, native fallback",status);
        picker=(Picker){0};
    }else if(!picker.armed&&!picker.keys&&picker.modal){
        static DWORD announced;
        if(announced!=picker.tick){announced=picker.tick;record("Picker visible",picker.size);}
    }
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

// These aligned eight-byte windows each contain an existing five-byte call.
// Only its rel32 operand changes. No relocated instructions or new stack frames.
static const BYTE windows[2][8]={
    {0x24,0x0c,0xe8,0xc7,0xff,0xff,0xff,0x83},
    {0x76,0x10,0xe8,0x52,0x4a,0x00,0x00,0x83}
};
static BOOL replaceCall(BYTE *p,LONG64 from,LONG64 to,DWORD protection,BOOL *changed){
    DWORD old,ignored;
    *changed=FALSE;
    if(!VirtualProtect(p,8,PAGE_EXECUTE_READWRITE,&old))return FALSE;
    *changed=InterlockedCompareExchange64((volatile LONG64*)p,to,from)==from;
    BOOL ok=FlushInstructionCache(GetCurrentProcess(),p,8);
    return VirtualProtect(p,8,protection,&ignored)&&ok&&*changed;
}
static BOOL installAll(BYTE *openSite,BYTE *closeSite,Change *menu){
    BYTE *site[]={openSite,closeSite};
    void *target[]={(void*)openStream,(void*)closeDescriptor};
    LONG64 old[2],next[2];
    DWORD protection[2];
    BOOL changed[2]={FALSE,FALSE};
    if(!IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE_DOUBLE))return FALSE;
    for(int i=0;i<2;i++){
        MEMORY_BASIC_INFORMATION info;
        if(((uintptr_t)site[i]&7)||!VirtualQuery(site[i],&info,sizeof info)||
           memcmp(site[i],windows[i],8))return FALSE;
        protection[i]=info.Protect;
        memcpy(old+i,windows[i],8);
        next[i]=old[i];
        DWORD delta=(DWORD)target[i]-(DWORD)(site[i]+7);
        memcpy((BYTE*)&next[i]+3,&delta,4);
    }
    for(int i=0;i<2;i++)
        if(!replaceCall(site[i],old[i],next[i],protection[i],changed+i))goto undo;
    if(install(menu,2))return TRUE;
undo:
    // Callbacks are passive until the worker sets active. Keep the ASI pinned.
    for(int i=1;i>=0;i--){
        BOOL restored;
        if(changed[i]&&!replaceCall(site[i],next[i],old[i],protection[i],&restored))
            record("ERROR restoring call site, exit game",i);
    }
    return FALSE;
}

static BOOL verified(BYTE *base){
    static const struct {DWORD va;BYTE bytes[8];} checks[]={
        {0x5172d9,{0x8b,0x40,0x14,0x3d,0x23,0x1c,0xa4,0x9e}},
        {0x6a7ee6,{0xe8,0x7a,0x4d,0,0,0x85,0xc0,0x75}},
        {0x6ac911,{0x53,0x55,0x56,0x57,0x8b,0x7c,0x24,0x14}},
        {0x6b56c4,{0x8b,0x44,0x24,4,0x3b,5,0xa4,0x84}},
        {0x5219ac,{0xe8,0x5f,0x65,0x18,0,0x83,0xc4,0x10}},
        {0x425d4b,{0xa1,0,0xa2,0x6e,0,0x85,0xc0,0x74}},
        {0x517240,{0x8b,0x44,0x24,4,0x83,0xf8,0x1e,0x75}},
        {0x5172c4,{0x83,0xf8,4,0x0f,0x85,0x9b,0,0}},
        {0x59923e,{0x8b,0x44,0x24,0x1c,0x8b,0x17,0x50,0x6a}},
        {0x59daa0,{0x56,0x8b,0xf1,0x8a,0x46,0x54,0x57,0x33}},
        {0x53b618,{0x56,0x8b,0xf1,0x8b,0x86,0x58,0x1d,4}}
    };
    for(unsigned i=0;i<sizeof checks/sizeof *checks;i++)
        if(memcmp(base+(checks[i].va-0x400000),checks[i].bytes,8))return FALSE;
    return !memcmp(base+0x2a7f18,windows[0],8)&&!memcmp(base+0x2a7eb8,windows[1],8)&&
        *(DWORD*)(base+0x2ceac4)==0x517240&&*(DWORD*)(base+0x2ceaf4)==0x59daa0&&
        *(DWORD*)(base+0x2ceb24)==0x517370;
}
#ifndef MOCK
static DWORD WINAPI worker(void *module){
    WCHAR path[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    BYTE *base=(BYTE*)GetModuleHandleW(NULL);
    if(!n||n>=MAX_PATH||base!=(BYTE*)0x400000||lstrcmpiW(path,GAME_ROOT L"ConflictGlobal.exe")||
        !matches_digest(path,identity))return 0;
    n=GetModuleFileNameW(module,path,MAX_PATH);
    if(!n||n>=MAX_PATH-4)return 1;
    lstrcatW(path,L".log");
    logFile=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(logFile==INVALID_HANDLE_VALUE)return 1;
    if(!verified(base)||!loadAtlas()){record("SKIP signatures or assets",0);return 1;}
    if(!personalSaves()){record("SKIP save directory",0);return 1;}
    if(!setupArchives(alternate)){record("SKIP mission variants or DLL",0);return 1;}
    Change set[]={
        {(void**)0x6ceac4,(void*)originalEvent,(void*)onEvent},
        {(void**)0x6ceaf4,(void*)originalPass,(void*)onPass}
    };
    if(!installAll(base+0x2a7f18,base+0x2a7eb8,set)){
        record("SKIP file or menu callback conflict",0);
        return 1;
    }
    InterlockedExchange(&active,1);
    record("ACTIVE Phase10B 4/5/6, installed default",installed);
    return 0;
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
