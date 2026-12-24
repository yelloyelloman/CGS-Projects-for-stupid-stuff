#define MOCK
#include "hud_marker.c"
#undef NDEBUG
#include <assert.h>
#ifdef NDEBUG
#error Tests need assertions
#endif
static BYTE ui[256],widget[320],tag[256];
static IDirect3DSurface9 surface,other;
static IDirect3DDevice9 graphics;
static DWORD tick;
static int refs,clears,mode,forwarded;
static BOOL device(IDirect3DDevice9 **d,DWORD *f){
    *d=&graphics;*f=tick;return mode!=1;
}
static HRESULT WINAPI viewport(IDirect3DDevice9 *d,D3DVIEWPORT9 *v){
    assert(d==&graphics);
    *v=(D3DVIEWPORT9){0,0,1920,1080,0,1};return mode==3?E_FAIL:S_OK;
}
static HRESULT WINAPI target(IDirect3DDevice9 *d,DWORD i,IDirect3DSurface9 **p){
    assert(d==&graphics);
    if(i && mode!=7)return D3DERR_NOTFOUND;
    *p=&surface;refs++;return S_OK;
}
static HRESULT WINAPI back(IDirect3DDevice9 *d,UINT chain,UINT i,D3DBACKBUFFER_TYPE t,IDirect3DSurface9 **p){
    assert(d==&graphics && !chain && !i && t==D3DBACKBUFFER_TYPE_MONO);
    *p=mode==5?&other:&surface;refs++;return S_OK;
}
static ULONG WINAPI release(IDirect3DSurface9 *p){
    assert(p==&surface||p==&other);assert(refs>0);return --refs;
}
static HRESULT WINAPI desc(IDirect3DSurface9 *p,D3DSURFACE_DESC *v){
    assert(p==&surface);v->Width=mode==6?960:1920;v->Height=1080;return S_OK;
}
static HRESULT WINAPI clearRect(IDirect3DDevice9 *d,DWORD n,const D3DRECT *r,DWORD flags,D3DCOLOR color,float z,DWORD stencil){
    assert(d==&graphics && n==1 && flags==D3DCLEAR_TARGET && color==0xff00d7ef && z==1 && !stencil);
    assert(r->x1==1320 && r->x2==1525 && r->y1==713 && r->y2==817);
    clears++;return mode==8?E_FAIL:S_OK;
}
static DWORD TC originalTag(BYTE *p,DWORD a,DWORD b,DWORD d,DWORD e,DWORD f){
    assert(p==tag && a==1 && b==2 && d==3 && e==4 && f==5);
    forwarded++;return 222;
}
static DWORD TC originalPass(BYTE *p){
    assert(p==ui);
    if(mode!=10)for(int j=0;j<5;j++){
        float y=545.0f-130.0f*j;memcpy(widget+0xc0,&y,4);
        assert(tagPass(tag,1,2,3,4,5)==222);
    }
    return 111;
}
static void put(BYTE *p,DWORD v){memcpy(p,&v,4);}
int wmain(int argc,WCHAR **argv){
    assert(argc==2&&matches_file(argv[1])&&!matches_file(argv[0]));
    IDirect3DSurface9Vtbl st={.Release=release,.GetDesc=desc};
    IDirect3DDevice9Vtbl dt={.GetViewport=viewport,.GetRenderTarget=target,.GetBackBuffer=back,.Clear=clearRect};
    graphics.lpVtbl=&dt;surface.lpVtbl=other.lpVtbl=&st;
    nativePass=originalPass;nativeTag=originalTag;
    tls=TlsAlloc();assert(tls!=TLS_OUT_OF_INDEXES);
    put(ui+0x88,(DWORD)widget);put(widget,0x6cc998);put(widget+0x18,0x27edfb96);
    put(widget+0x20,0x0370c1ff);put(widget+0xf4,(DWORD)tag);widget[0x81]=5;
    float rect[]={1548,155.25f,228,675};memcpy(widget+0x24,rect,16);
    void **v=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    assert(v);v[0]=(void*)originalPass;v[1]=(void*)originalTag;
    Change set[]={{v,(void*)originalPass,(void*)groupPass},{v+1,NULL,(void*)tagPass}};
    DWORD old;assert(VirtualProtect(v,4096,PAGE_READONLY,&old));
    assert(!install(set,2)&&v[0]==(void*)originalPass);
    set[1].from=(void*)originalTag;assert(install(set,2));
    MEMORY_BASIC_INFORMATION info;assert(VirtualQuery(v,&info,sizeof info)&&info.Protect==PAGE_READONLY);
    assert(groupPass(ui)==111 && clears==0);
    active=1;
    for(tick=0;tick<1000;tick++){
        assert(((Pass)v[0])(ui)==111 && !refs);
        assert(groupPass(ui)==111 && !refs && lastReason==2);
    }
    assert(clears==1000 && draws==1000 && forwarded==10005 && duplicates==1000);
    int modes[]={1,3,4,5,6,7,8,9,10};
    for(unsigned i=0;i<sizeof modes/sizeof *modes;i++){
        tick++;mode=modes[i];widget[0x81]=mode==9?4:5;
        float x=mode==4?NAN:1548;memcpy(widget+0x24,&x,4);
        assert(groupPass(ui)==111 && !refs && lastReason==mode && !TlsGetValue(tls));
    }
    assert(clears==1001 && failed==1 && draws==1000);
    TlsFree(tls);VirtualFree(v,0,MEM_RELEASE);
    puts("PASS: forwarding, 1000 frames, duplicate guard, layout, hidden list, invalid device/target, COM release");
    return 0;
}
