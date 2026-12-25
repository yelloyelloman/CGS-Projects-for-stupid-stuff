// Offsets apply only to the verified local catalog. No art is embedded.
#define GAME_ROOT L"D:\\Games\\CGSMPS\\Conflict Global Terror\\"
static const BYTE catalogHash[]={0xf2,0xc6,0x5e,0xa9,0x18,0x3f,0xa5,0x0c,0x5f,0xf3,0xc4,0x01,0x21,0xc9,0x3c,0x9e,0x6d,0xab,0x02,0x7b,0xf0,0xd4,0x02,0xc6,0xb8,0x25,0xe7,0x0d,0x32,0xe8,0xeb,0xd1};
static const BYTE missionHash[]={0x6d,0x9c,0x27,0x4e,0xcd,0x3e,0xf0,0x39,0x23,0x24,0x4c,0x2e,0x37,0xb3,0xaf,0xbb,0x23,0x22,0x84,0x50,0x0f,0x8f,0xf2,0x91,0x68,0xa1,0x5b,0x0b,0x3c,0xd2,0xaf,0x28};

typedef struct {WORD x,y,w,h;short dx,dy;} Sprite;
static Sprite sprites[160];
static BYTE compressed[2][262144];
static IDirect3DTexture9 *atlas[2];
static IDirect3DDevice9 *ownerDevice;
static BOOL slice(HANDLE f,DWORD pos,void *dst,DWORD len){
    DWORD n;
    return SetFilePointer(f,pos,NULL,FILE_BEGIN)==pos && ReadFile(f,dst,len,&n,NULL)&&n==len;
}

static BOOL loadAtlas(void){
    const WCHAR *path=GAME_ROOT L"catalog.dat";
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    BOOL ok=matches_digest(path,catalogHash)&&matches_digest(GAME_ROOT L"mission01.dat",missionHash);
    for(int i=0;i<2&&ok;i++){
        DWORD pos=i?8527918:1596717;
        BYTE header[128];
        ok=slice(f,pos,header,128)&&!memcmp(header,"DDS ",4)&&
            !memcmp(header+84,i?"DXT3":"DXT5",4)&&slice(f,pos+128,compressed[i],262144);
        for(int j=i?102:74;ok&&j<=(i?159:84);j++){
            Sprite *s=sprites+j;
            ok=slice(f,(i?2970892:3041624)+284+272*j+260,s,sizeof *s)&&
                s->w&&s->h&&s->x+s->w<=1024&&s->y+s->h<=256;
        }
    }
    CloseHandle(f);
    return ok&&sprites[134].w==40&&sprites[75].w==144;
}
static void releaseAtlas(void){
    for(int i=0;i<2;i++){
        if(atlas[i])IDirect3DTexture9_Release(atlas[i]);
        atlas[i]=NULL;
    }
    ownerDevice=NULL;
}
static BOOL upload(IDirect3DDevice9 *dev){
    if(ownerDevice==dev&&atlas[0]&&atlas[1])return TRUE;
    releaseAtlas();
    for(int j=0;j<2;j++){
        if(FAILED(IDirect3DDevice9_CreateTexture(dev,1024,256,1,0,j?D3DFMT_DXT3:D3DFMT_DXT5,
            D3DPOOL_MANAGED,&atlas[j],NULL))||!atlas[j])goto fail;
        D3DLOCKED_RECT bits;
        if(FAILED(IDirect3DTexture9_LockRect(atlas[j],0,&bits,NULL,0)))goto fail;
        BOOL ok=bits.Pitch>=4096&&bits.Pitch<=65536&&bits.pBits;
        if(ok)for(int i=0;i<64;i++)memcpy((BYTE*)bits.pBits+i*bits.Pitch,compressed[j]+i*4096,4096);
        if(FAILED(IDirect3DTexture9_UnlockRect(atlas[j],0))||!ok)goto fail;
    }
    ownerDevice=dev;return TRUE;
fail:
    releaseAtlas();return FALSE;
}
typedef struct {float x,y,z,w;DWORD rgba;float u,v;} Vertex;
static Vertex verts[6*256];
static unsigned used,bars,letters;
static float scale,ox,oy;
static BOOL geometry;
static void quad(int id,float x,float y,float w,float h,DWORD top,DWORD bottom){
    if(used+6>sizeof verts/sizeof *verts||id<0||id>159){geometry=FALSE;return;}
    Sprite s=sprites[id];
    const int corner[]={0,1,2,2,1,3};
    for(int i=0;i<6;i++){
        int a=corner[i]&1,b=corner[i]>>1;
        verts[used++]=(Vertex){ox+(x+w*a)*scale-.5f,oy+(y+h*b)*scale-.5f,0,1,
            b?bottom:top,(s.x+.5f+a*(s.w-1))/1024,(s.y+.5f+b*(s.h-1))/256};
    }
}
static void band(float x,float y,float w,float h,DWORD a,DWORD b){quad(0,x,y,w,h,a,b);}
static void bar(float y,DWORD tint){
    quad(74,146,y,16,29,tint,tint);
    quad(75,162,y,316,29,tint,tint);
    quad(76,478,y,16,29,tint,tint);
}
static void label(const char *str,float x,float baseline,float height,DWORD color){
    float w=0,k=height/25;
    for(const char *p=str;*p;p++){
        if(*p!=' '&&(*p<33||*p>90)){geometry=FALSE;return;}
        w+=*p==' '?18:sprites[*p+69].w+2;
    }
    x-=w*k*.5f;
    for(;*str;str++){
        if(*str==' '){x+=18*k;continue;}
        int id=*str+69;
        Sprite s=sprites[id];
        quad(id,x,baseline+k*s.dy,k*s.w,k*s.h,color,color);
        x+=k*(s.w+2);
    }
}
static BOOL compose(DWORD width,DWORD height,int size){
    if(width<640||height<360||width>16384||height>16384||size<4||size>10)return FALSE;
    scale=fminf(width/640.f,height/400.f);
    ox=width*.5f-320*scale;oy=height*.5f-200*scale;
    used=0;geometry=TRUE;
    float left=-ox/scale,wide=width/scale;
    band(left,-oy/scale,wide,height/scale,0xff03101e,0xff053a49);
    band(left,0,wide,200,0x00035f75,0x95035970);
    band(left,200,wide,200,0x95035970,0x00035f75);
    band(left,43,wide,13,0xff699edd,0xff183964);
    band(left,56,wide,13,0xff183964,0xff35659b);
    band(left,43,wide,1,0xffbbdbff,0xff618cbb);
    band(left,69,wide,1,0xff8abbe9,0xff719cce);
    band(left,343,wide,14,0xff578fc4,0xff112c55);
    band(left,357,wide,14,0xff112c55,0xff4478a8);
    band(left,343,wide,1,0xffc0dfff,0xff7199c0);
    band(left,371,wide,1,0xff95bfe4,0xff7199c0);
    for(int i=4;i<=10;i++){
        float x=320+(i-7)*44;
        DWORD c=i==size?0xffffe586:0xff6299b5;
        band(x-17,229,34,i==size?2:1,c,c);
    }
    bars=used;
    bar(157,0xffffdf8a);
    quad(84,149,159,60,24,0xffffe37d,0xffffe37d);
    bar(268,size==6?0xff77baff:0xff55768c);
    letters=used;
    label("SQUAD SIZE",320,62,13,0xffffffff);
    label("NEW GAME  /  PREVIEW",320,127,8,0xff9ed9ed);
    label("<",181,177,12,0xfffff5bb);
    label(">",459,177,12,0xfffff5bb);
    char row[24];snprintf(row,sizeof row,"%d SOLDIERS",size);
    label(row,320,178,13,0xffffffff);
    for(int i=4;i<=10;i++){
        snprintf(row,sizeof row,"%d",i);
        label(row,320+(i-7)*44,219,10,i==size?0xffffeb88:0xffb0d9ef);
    }
    label(size==6?"CONTINUE":"PREVIEW ONLY",320,287,11,size==6?0xffffffff:0xffb7cbd5);
    label(size==6?"6 SOLDIERS INSTALLED":"SELECT 6 TO CONTINUE",320,316,8,0xffaed7e7);
    label("ESC  BACK",133,361,9,0xffcfeaff);
    label("<  >  SIZE",320,361,9,0xffcfeaff);
    label("ENTER  SELECT",501,361,9,0xffcfeaff);
    return geometry;
}
