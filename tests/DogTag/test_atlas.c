#define MOCK
#include "hud_atlas.c"
#undef NDEBUG
#include <assert.h>
#ifdef NDEBUG
#error Tests need assertions
#endif
static BYTE ui[256],widget[320],tag[256];
static IDirect3DSurface9 surface,other;
static IDirect3DDevice9 graphics;
static DWORD tick;
static int refs,drawsCalled,mode,forwarded;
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
static IDirect3DStateBlock9 state;
static int captured,dirty,restores,applyFailures;
static HRESULT WINAPI releaseStateImpl(IDirect3DStateBlock9 *p){
    assert(p==&state && !dirty);return --refs;
}
static ULONG WINAPI releaseState(IDirect3DStateBlock9 *p){return (ULONG)releaseStateImpl(p);}
static HRESULT WINAPI captureState(IDirect3DStateBlock9 *p){
    assert(p==&state && !dirty);
    if(mode==13)return E_FAIL;
    captured=1;return S_OK;
}
static HRESULT WINAPI applyState(IDirect3DStateBlock9 *p){
    assert(p==&state && captured);restores++;captured=dirty=0;
    if(mode==15){applyFailures++;return E_FAIL;}
    return S_OK;
}
static HRESULT WINAPI createState(IDirect3DDevice9 *d,D3DSTATEBLOCKTYPE type,IDirect3DStateBlock9 **out){
    assert(d==&graphics && type==D3DSBT_ALL && !dirty);
    if(mode==12)return E_FAIL;
    *out=&state;refs++;return S_OK;
}
static HRESULT WINAPI vs(IDirect3DDevice9 *d,IDirect3DVertexShader9 *p){
    assert(d==&graphics && !p && captured);dirty=1;return S_OK;
}
static HRESULT WINAPI ps(IDirect3DDevice9 *d,IDirect3DPixelShader9 *p){
    assert(d==&graphics && !p && dirty);return S_OK;
}
static HRESULT WINAPI tex(IDirect3DDevice9 *d,DWORD stage,IDirect3DBaseTexture9 *p){
    assert(d==&graphics && stage==0 && p==(IDirect3DBaseTexture9*)atlas && dirty);return S_OK;
}
static HRESULT WINAPI fvf(IDirect3DDevice9 *d,DWORD fmt){
    assert(d==&graphics && fmt==(D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_TEX1) && dirty);return S_OK;
}
static HRESULT WINAPI renderState(IDirect3DDevice9 *d,D3DRENDERSTATETYPE setting,DWORD v){
    assert(d==&graphics && dirty);
    if(setting==D3DRS_ZWRITEENABLE)assert(!v);
    if(setting==D3DRS_COLORWRITEENABLE)assert(v==7);
    return mode==14?E_FAIL:S_OK;
}
static HRESULT WINAPI stageState(IDirect3DDevice9 *d,DWORD stage,D3DTEXTURESTAGESTATETYPE s,DWORD v){
    assert(d==&graphics && dirty && stage<2);
    if(s==D3DTSS_COLOROP || s==D3DTSS_ALPHAOP)assert(v==(stage?D3DTOP_DISABLE:D3DTOP_MODULATE));
    else if(s==D3DTSS_COLORARG1||s==D3DTSS_ALPHAARG1)assert(v==D3DTA_TEXTURE);
    return S_OK;
}
static HRESULT WINAPI draw(IDirect3DDevice9 *d,D3DPRIMITIVETYPE type,UINT count,const void *data,UINT stride){
    assert(d==&graphics && type==D3DPT_TRIANGLELIST && count>=10 && data==verts && stride==sizeof(Vertex));
    assert(captured && dirty && count*3==used);
    for(unsigned i=0;i<used;i++){
        assert(verts[i].x>=1276.5f && verts[i].x<=1513.5f);
        assert(verts[i].y>=686.5f && verts[i].y<=812.5f);
    }
    drawsCalled++;return mode==8?E_FAIL:S_OK;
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
static HRESULT WINAPI sampler(IDirect3DDevice9 *d,DWORD stage,D3DSAMPLERSTATETYPE type,DWORD value){
    (void)type;(void)value;assert(d==&graphics && stage==0 && dirty);return S_OK;
}
static BYTE player[0x450],units[6][0x1000],roles[6][0x244];
static void testRoster(void){
    put(widget+0xd8,(DWORD)player);
    put(player+0x448,(DWORD)units[1]);
    put(units[1]+0x6e8,(DWORD)units[2]);
    put(units[2]+0x6c8,(DWORD)units[1]);
    put(units[2]+0x360,2);
    for(int i=0;i<6;i++){
        put(units[i]+8,ids[i]);put(units[i]+0x24,(DWORD)roles[i]);
        roles[i][0x243]=(BYTE)(i%4);
        if(i)put(units[i]+0x18,(DWORD)units[i-1]);
        float hp[]={90,1,180};memcpy(units[i]+0x13c,hp,sizeof hp);
    }
    mockHead=(DWORD)units[5];
    for(int missing=5;missing>=0;missing--){
        int j=0;
        for(int i=5;i>=0;i--)if(i!=missing)put(widget+0xdc+4*j++,(DWORD)units[i]);
        assert(!inspectRoster(widget,&view) && view.missing==missing && view.leader==1);
        assert(view.linked==4 && view.slots==4 && view.seen==63);
        assert(fraction(view.unit+missing)==.5f);
        assert(makeCard((D3DRECT){30,20,267,145}) && used==((missing==2||missing==1)?90:84));
    }
    put(widget+0xdc,(DWORD)units[4]);assert(inspectRoster(widget,&view)==5);
    put(widget+0xdc,(DWORD)units[5]);
    put(units[0]+0x18,mockHead);assert(inspectRoster(widget,&view)==3);
    put(units[0]+0x18,0);
    put(units[1]+0x18,0);assert(inspectRoster(widget,&view)==4);
    put(units[1]+0x18,(DWORD)units[0]);
    put(units[0]+0x144,0x7fc00000);assert(inspectRoster(widget,&view)==7);
    float hp=180;memcpy(units[0]+0x144,&hp,4);
    roles[0][0x243]=9;assert(inspectRoster(widget,&view)==7);roles[0][0x243]=3;
    puts("PASS: six omissions, duplicate, cycle, incomplete chain, invalid health/role, owner and slot masks");
}
int wmain(int argc,WCHAR **argv){
    assert(argc==2&&matches_digest(argv[1],identity)&&!matches_digest(argv[0],identity));
    assert(loadAtlas());
    testRoster();
    static IDirect3DTexture9 texture;
    atlas=&texture;ownerDevice=&graphics;
    (void)releaseAtlas;
    IDirect3DSurface9Vtbl st={.Release=release,.GetDesc=desc};
    IDirect3DDevice9Vtbl dt={.GetViewport=viewport,.GetRenderTarget=target,.GetBackBuffer=back,.CreateStateBlock=createState,
        .SetVertexShader=vs,.SetPixelShader=ps,.SetFVF=fvf,.SetTexture=tex,.SetRenderState=renderState,
        .SetTextureStageState=stageState,.SetSamplerState=sampler,.DrawPrimitiveUP=draw};
    IDirect3DStateBlock9Vtbl block={.Release=releaseState,.Apply=applyState,.Capture=captureState};
    state.lpVtbl=&block;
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
    assert(groupPass(ui)==111 && drawsCalled==0);
    active=1;
    for(tick=0;tick<1000;tick++){
        assert(((Pass)v[0])(ui)==111 && !refs);
        assert(groupPass(ui)==111 && !refs && lastReason==2);
    }
    assert(drawsCalled==1000 && draws==1000 && forwarded==10005 && duplicates==1000);
    int modes[]={1,3,4,5,6,7,8,9,10,12,13,14,15};
    for(unsigned i=0;i<sizeof modes/sizeof *modes;i++){
        tick++;mode=modes[i];widget[0x81]=mode==9?4:5;
        float x=mode==4?NAN:1548;memcpy(widget+0x24,&x,4);
        assert(groupPass(ui)==111 && !refs && lastReason==mode && !TlsGetValue(tls));
    }
    assert(drawsCalled==1002 && failed==5 && draws==1000 && !active && applyFailures==1 && restores==1003);
    assert(!dirty && !refs && !captured && groupPass(ui)==111 && drawsCalled==1002);
    printf("Triangles: %u. Restore attempts: %d.\n",used/3,restores);
    TlsFree(tls);VirtualFree(v,0,MEM_RELEASE);
    puts("PASS: forwarding, 1000 atlas frames, graphics failure paths, duplicate guard, layout, hidden list, invalid device/target, COM release");
    return 0;
}
