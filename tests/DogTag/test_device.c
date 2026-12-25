// Optional native Windows D3D9 smoke test. Run in a separate folder without game wrappers.
#define MOCK
#include "hud_atlas.c"
static BOOL device(IDirect3DDevice9 **d,DWORD *f){(void)d;(void)f;return FALSE;}
#define CHECK(expr) do{HRESULT result=(expr);if(FAILED(result)){printf("line %d: %08lx\n",__LINE__,(DWORD)result);return 1;}}while(0)
int main(int argc,char **argv){
    if(!loadAtlas())return 8;
    view.missing=0;view.leader=(argc>1&&atoi(argv[1])==3)?0:1;view.linked=1;view.early=TRUE;
    view.unit[0]=(Soldier){.role=argc>1?atoi(argv[1]):0,.life=140,.initial=180,.state=2};
    HWND hwnd=CreateWindowW(L"STATIC",L"CGS HUD offline",WS_POPUP,0,0,320,180,NULL,NULL,NULL,NULL);
    IDirect3D9 *api=Direct3DCreate9(D3D_SDK_VERSION);
    if(!hwnd || !api)return 2;
    D3DPRESENT_PARAMETERS pp={0};
    pp.Windowed=TRUE;pp.hDeviceWindow=hwnd;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;
    pp.BackBufferWidth=320;pp.BackBufferHeight=180;pp.BackBufferFormat=D3DFMT_X8R8G8B8;
    IDirect3DDevice9 *d=NULL;
    CHECK(IDirect3D9_CreateDevice(api,0,D3DDEVTYPE_HAL,hwnd,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&d));
    CHECK(IDirect3DDevice9_Clear(d,0,NULL,D3DCLEAR_TARGET,0xff5f4e36,1,0));
    CHECK(IDirect3DDevice9_SetRenderState(d,D3DRS_ALPHABLENDENABLE,FALSE));
    CHECK(IDirect3DDevice9_SetRenderState(d,D3DRS_COLORWRITEENABLE,15));
    CHECK(IDirect3DDevice9_SetFVF(d,D3DFVF_XYZ));
    IDirect3DVertexBuffer9 *vb=NULL,*vout=NULL;
    CHECK(IDirect3DDevice9_CreateVertexBuffer(d,96,0,D3DFVF_XYZ,D3DPOOL_DEFAULT,&vb,NULL));
    CHECK(IDirect3DDevice9_SetStreamSource(d,0,vb,0,12));
    CHECK(IDirect3DDevice9_BeginScene(d));
    LONG why=renderCard(d,(D3DRECT){30,20,267,145});
    CHECK(IDirect3DDevice9_EndScene(d));
    if(why){printf("draw reason %ld\n",why);return 3;}
    DWORD blend,mask,fvf;UINT offset,stride;
    CHECK(IDirect3DDevice9_GetRenderState(d,D3DRS_ALPHABLENDENABLE,&blend));
    CHECK(IDirect3DDevice9_GetRenderState(d,D3DRS_COLORWRITEENABLE,&mask));
    CHECK(IDirect3DDevice9_GetFVF(d,&fvf));
    CHECK(IDirect3DDevice9_GetStreamSource(d,0,&vout,&offset,&stride));
    if(blend || mask!=15 || fvf!=D3DFVF_XYZ || vout!=vb || stride!=12 || offset)return 4;
    DWORD filter;
    IDirect3DBaseTexture9 *after=NULL;
    CHECK(IDirect3DDevice9_GetTexture(d,0,&after));
    CHECK(IDirect3DDevice9_GetSamplerState(d,0,D3DSAMP_MINFILTER,&filter));
    if(after||filter!=D3DTEXF_POINT)return 7;
    IDirect3DSurface9 *bb=NULL,*read=NULL;
    CHECK(IDirect3DDevice9_GetRenderTarget(d,0,&bb));
    CHECK(IDirect3DDevice9_CreateOffscreenPlainSurface(d,320,180,pp.BackBufferFormat,D3DPOOL_SYSTEMMEM,&read,NULL));
    CHECK(IDirect3DDevice9_GetRenderTargetData(d,bb,read));
    D3DLOCKED_RECT bits;
    CHECK(IDirect3DSurface9_LockRect(read,&bits,NULL,D3DLOCK_READONLY));
    unsigned count=0,outside=0;
    FILE *f=fopen("card.bgra","wb");
    if(!f)return 5;
    for(int y=0;y<180;y++){
        DWORD *pixels=(DWORD*)((BYTE*)bits.pBits+y*bits.Pitch);
        fwrite(pixels,4,320,f);
        for(int x=0;x<320;x++)if((pixels[x]&0xffffff)!=0x5f4e36){
            count++;if(x<30||x>=267||y<20||y>=145)outside++;
        }
    }
    fclose(f);
    CHECK(IDirect3DSurface9_UnlockRect(read));
    IDirect3DSurface9_Release(read);IDirect3DSurface9_Release(bb);
    IDirect3DVertexBuffer9_Release(vout);IDirect3DVertexBuffer9_Release(vb);
    releaseAtlas();IDirect3DDevice9_Release(d);IDirect3D9_Release(api);DestroyWindow(hwnd);
    printf("Native D3D9: %u changed pixels, %u outside, blend/mask/FVF/stream restored\n",count,outside);
    return count<10000||outside?6:0;
}
