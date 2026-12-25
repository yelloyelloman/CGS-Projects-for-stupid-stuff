#define MOCK
#include "menu.c"
#undef NDEBUG
#include <assert.h>
static int fired,draws;
static LONG status;
static LONG paint(void){draws++;return status;}
static DWORD TC passthrough(BYTE *p){assert(p);return 123;}
static DWORD TC event(BYTE *p,DWORD ev,BYTE *from){
    (void)from;assert(p);if(ev==4)fired++;return 99;
}
static void tests(void){
    assert(matches_digest(GAME_ROOT L"ConflictGlobal.exe",identity)&&loadAtlas());
    HANDLE f=CreateFileW(GAME_ROOT L"ConflictGlobal.exe",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    assert(f!=INVALID_HANDLE_VALUE);
    HANDLE map=CreateFileMappingW(f,NULL,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,NULL);assert(map);
    BYTE *base=MapViewOfFile(map,FILE_MAP_READ,0,0,0);assert(base&&verified(base));
    UnmapViewOfFile(base);CloseHandle(map);CloseHandle(f);
    void **v=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);assert(v);
    v[0]=(void*)event;v[1]=(void*)passthrough;
    Change set[]={{v,(void*)event,(void*)onEvent},{v+1,NULL,(void*)onPass}};
    DWORD old;
    assert(VirtualProtect(v,4096,PAGE_READONLY,&old));
    assert(!install(set,2)&&v[0]==(void*)event);
    set[1].from=(void*)passthrough;assert(install(set,2));
    MEMORY_BASIC_INFORMATION info;
    assert(VirtualQuery(v,&info,sizeof info)&&info.Protect==PAGE_READONLY);
    active=1;originalPass=passthrough;originalEvent=event;
    Event send=(Event)v[0];Pass draw=(Pass)v[1];
    DWORD screen=0x6ceaa8,prev=0x6ceb08,other=0x6ce710;
    BYTE *self=(BYTE*)&screen,*from=(BYTE*)&prev;
    assert(send(self,0x15,(BYTE*)&other)==99&&draw(self)==123&&!draws);
    assert(send(self,0x15,from)==99&&picker.modal&&picker.size==6&&draw(self)==123&&draws==1);
    DWORD now=picker.tick+400;
    assert(send(self,4,self)==1&&!fired);
    input(&picker,now,ACCEPT,0,TRUE);assert(!picker.armed);
    input(&picker,now,0,0,TRUE);assert(picker.armed);
    for(int i=0;i<7;i++){
        input(&picker,now,RIGHT,0,TRUE);input(&picker,now,RIGHT,0,TRUE);input(&picker,now,0,0,TRUE);
        assert(picker.size==4+(i+3)%7);
    }
    input(&picker,now,LEFT,0,TRUE);assert(picker.size==5);
    input(&picker,now,ACCEPT,0,TRUE);assert(picker.modal);
    input(&picker,now,CLICK,hitAt(276,212),TRUE);assert(picker.size==6);
    input(&picker,now,0,0,TRUE);input(&picker,now,ACCEPT,0,TRUE);
    assert(!picker.modal&&picker.guard&&send(self,4,self)==1&&!fired);
    input(&picker,now+500,0,0,TRUE);
    assert(send(self,4,self)==99&&fired==1);
    send(self,0x15,from);assert(send(self,5,self)==99&&!picker.modal);
    send(self,0x15,from);status=5;assert(draw(self)==123&&!picker.modal);
    assert(VirtualFree(v,0,MEM_RELEASE));
    for(int i=4;i<=10;i++){
        assert(compose(640,480,i)&&compose(1920,1080,i)&&compose(2560,1080,i));
    }
    puts("PASS hashes, mapped signatures, x86 callbacks, slot conflict and protections, entry, navigation, held keys, guard, fallback");
}
#define CHECK(expr) do{HRESULT result=(expr);if(FAILED(result)){printf("line %d: %08lx\n",__LINE__,(DWORD)result);return 1;}}while(0)
int main(int argc,char **argv){
    tests();
    int size=argc>1?atoi(argv[1]):6;
    HWND hwnd=CreateWindowW(L"STATIC",L"Squad Menu offline",WS_POPUP,0,0,960,540,NULL,NULL,NULL,NULL);
    IDirect3D9 *api=Direct3DCreate9(D3D_SDK_VERSION);
    if(!hwnd || !api)return 2;
    D3DPRESENT_PARAMETERS pp={0};
    pp.Windowed=TRUE;pp.hDeviceWindow=hwnd;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;
    pp.BackBufferWidth=960;pp.BackBufferHeight=540;pp.BackBufferFormat=D3DFMT_X8R8G8B8;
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
    LONG why=renderMenu(d,960,540,size);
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
    CHECK(IDirect3DDevice9_CreateOffscreenPlainSurface(d,960,540,pp.BackBufferFormat,D3DPOOL_SYSTEMMEM,&read,NULL));
    CHECK(IDirect3DDevice9_GetRenderTargetData(d,bb,read));
    D3DLOCKED_RECT bits;
    CHECK(IDirect3DSurface9_LockRect(read,&bits,NULL,D3DLOCK_READONLY));
    unsigned count=0,outside=0;
    FILE *f=fopen("menu.bgra","wb");
    if(!f)return 5;
    for(int y=0;y<540;y++){
        DWORD *pixels=(DWORD*)((BYTE*)bits.pBits+y*bits.Pitch);
        fwrite(pixels,4,960,f);
        for(int x=0;x<960;x++)if((pixels[x]&0xffffff)!=0x5f4e36){
            count++;if(x>=960||y>=540)outside++;
        }
    }
    fclose(f);
    CHECK(IDirect3DSurface9_UnlockRect(read));
    IDirect3DSurface9_Release(read);IDirect3DSurface9_Release(bb);
    IDirect3DVertexBuffer9_Release(vout);IDirect3DVertexBuffer9_Release(vb);
    releaseAtlas();IDirect3DDevice9_Release(d);IDirect3D9_Release(api);DestroyWindow(hwnd);
    printf("Native D3D9: %u changed pixels, %u outside, blend/mask/FVF/stream restored\n",count,outside);
    return count<510000||outside?6:0;
}
