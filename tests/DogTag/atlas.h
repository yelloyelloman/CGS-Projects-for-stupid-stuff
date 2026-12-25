// Offsets apply only to the verified local catalog. No art is embedded.
#define GAME_ROOT L"D:\\Games\\CGSMPS\\Conflict Global Terror\\"
static const BYTE catalogHash[]={0xf2,0xc6,0x5e,0xa9,0x18,0x3f,0xa5,0x0c,0x5f,0xf3,0xc4,0x01,0x21,0xc9,0x3c,0x9e,0x6d,0xab,0x02,0x7b,0xf0,0xd4,0x02,0xc6,0xb8,0x25,0xe7,0x0d,0x32,0xe8,0xeb,0xd1};
static const BYTE missionHash[]={0x6d,0x9c,0x27,0x4e,0xcd,0x3e,0xf0,0x39,0x23,0x24,0x4c,0x2e,0x37,0xb3,0xaf,0xbb,0x23,0x22,0x84,0x50,0x0f,0x8f,0xf2,0x91,0x68,0xa1,0x5b,0x0b,0x3c,0xd2,0xaf,0x28};
#ifdef CGS_SQUAD_SIZE
#include "../SquadSize/mission_check.h"
#else
static BOOL supportedMissionSet(void){return matches_digest(GAME_ROOT L"mission01.dat",missionHash);}
#endif
static BYTE compressed[262144];
typedef struct {WORD x,y,w,h;} Sprite;
static Sprite sprites[142];
typedef struct {float x,y,w,h;} Box;
enum {TAG,LEFT,RIGHT,ORDER,PORTRAIT,HEALTH,NAME};
static Box boxes[7];
static BOOL slice(HANDLE f,DWORD pos,void *dst,DWORD len){
    DWORD n;
    return SetFilePointer(f,pos,NULL,FILE_BEGIN)==pos && ReadFile(f,dst,len,&n,NULL)&&n==len;
}
static float edge[4];
static BOOL loadAtlas(void){
    const WCHAR *catalog=GAME_ROOT L"catalog.dat";
    HANDLE f=CreateFileW(catalog,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    BYTE hdr[128];
    BOOL ok=matches_digest(catalog,catalogHash)&&supportedMissionSet()&&
        slice(f,1596717,hdr,sizeof hdr)&&!memcmp(hdr,"DDS ",4)&&word(hdr+4)==124&&
        word(hdr+12)==256&&word(hdr+16)==1024&&!memcmp(hdr+84,"DXT5",4)&&
        slice(f,1596717+128,compressed,sizeof compressed);
    for(unsigned i=0;ok && i<142;i++)
        ok=slice(f,3041624+284+272*i+260,&sprites[i],sizeof(Sprite));
    const DWORD offsets[]={22326,22492,22680,23035,23202,23374,24184};
    for(unsigned i=0;ok && i<7;i++)
        ok=slice(f,7605855+offsets[i],&boxes[i],sizeof(Box));
    ok=ok && slice(f,7477269+22786,edge,sizeof edge);
    CloseHandle(f);
    return ok && boxes[TAG].w==72 && boxes[TAG].h==57 && sprites[93].h==23;
}
static IDirect3DTexture9 *atlas;
static IDirect3DDevice9 *ownerDevice;
static void releaseAtlas(void){
    if(atlas)IDirect3DTexture9_Release(atlas);
    atlas=NULL;ownerDevice=NULL;
}
static BOOL upload(IDirect3DDevice9 *dev){
    if(atlas && ownerDevice==dev)return TRUE;
    releaseAtlas();
    IDirect3DTexture9 *t=NULL;
    if(FAILED(IDirect3DDevice9_CreateTexture(dev,1024,256,1,0,D3DFMT_DXT5,D3DPOOL_MANAGED,&t,NULL))||!t)return FALSE;
    D3DLOCKED_RECT bits;
    if(SUCCEEDED(IDirect3DTexture9_LockRect(t,0,&bits,NULL,0))){
        BOOL ok=bits.Pitch>=4096 && bits.Pitch<=65536 && bits.pBits;
        if(ok)for(int i=0;i<64;i++)memcpy((BYTE*)bits.pBits+i*bits.Pitch,compressed+i*4096,4096);
        if(SUCCEEDED(IDirect3DTexture9_UnlockRect(t,0)) && ok){
            atlas=t;ownerDevice=dev;return TRUE;
        }
    }
    IDirect3DTexture9_Release(t);
    return FALSE;
}
typedef struct {float x,y,z,w;DWORD rgba;float u,v;} Vertex;
static Vertex verts[6*24];
static unsigned used;
static BOOL quad(D3DRECT rect,Box b,unsigned index,Box src,DWORD tint){
    if(index>=142||used+6>sizeof verts/sizeof *verts)return FALSE;
    Sprite s=sprites[index];
    if(!s.w||!s.h||s.x+s.w>1024||s.y+s.h>256)return FALSE;
    if(view.leader!=view.missing)tint=(tint&0xffffff)|(((tint>>24)*7/10)<<24);
    const int corner[]={0,1,2,2,1,3};
    for(int i=0;i<6;i++){
        float a=corner[i]&1,d=corner[i]>>1;
        float x=(b.x+a*b.w)/72, y=(b.y+d*b.h)/57;
        if(!(x>=0 && x<=1 && y>=0 && y<=1))return FALSE;
        // Approximate the lower-row perspective without changing native widgets.
        float q=1/(1+.065f*(1-x));
        x*=q;y=(.92f*y+1.17f)*q-1.09f;
        verts[used++]=(Vertex){rect.x1-.5f+x*(rect.x2-rect.x1),rect.y1-.5f+y*(rect.y2-rect.y1),
            0,q,tint,(s.x+src.x+a*src.w)/1024,(s.y+src.y+d*src.h)/256};
    }
    return TRUE;
}
static BOOL sprite(D3DRECT r,Box b,unsigned i,float fill,DWORD tint){
    if(fill<=0)return TRUE;
    if(i>=142)return FALSE;
    b.w*=fill;
    return quad(r,b,i,(Box){.5f,.5f,(sprites[i].w-1)*fill,sprites[i].h-1},tint);
}
static BOOL frame(D3DRECT r){
    // Preserve the catalog's dog-tag corners. Only the middle bands stretch.
    float x[]={0,edge[0],72-edge[1],72},y[]={0,edge[2],57-edge[3],57};
    float u[]={.5f,edge[0],46-edge[1],45.5f},v[]={.5f,edge[2],53-edge[3],52.5f};
    for(int j=0;j<3;j++)for(int i=0;i<3;i++){
        Box dst={x[i],y[j],x[i+1]-x[i],y[j+1]-y[j]};
        Box src={u[i],v[j],u[i+1]-u[i],v[j+1]-v[j]};
        if(!quad(r,dst,123,src,0xcd75aaff))return FALSE;
    }
    return TRUE;
}
static BOOL makeCard(D3DRECT rect){
    const unsigned names[]={2,59,17,view.early?32:115};
    const unsigned faces[]={93,96,94,view.early?95:98};
    used=0;
    if(view.reason || view.missing<0 || view.missing>=6)return FALSE;
    Soldier *m=view.unit+view.missing;
    unsigned role=m->role;
    if(role>3)return FALSE;
    Box label=boxes[NAME];
    float width=sprites[names[role]].w;
    label.x+=(label.w-width)*.5f;label.w=width;
    BOOL following=m->state==2 && (view.linked&(1u<<view.missing));
    BOOL selected=view.leader==view.missing;
    unsigned icon=selected?101+(GetTickCount()/220)%4:following?46:0;
    Box order=boxes[ORDER];
    if(icon){
        float w=sprites[icon].w,h=fminf(order.h,sprites[icon].h);
        order=(Box){order.x+(order.w-w)/2,order.y+(order.h-h)/2,w,h};
    }
    return frame(rect) &&
        sprite(rect,boxes[LEFT],57,1,0x4600101d) &&
        sprite(rect,boxes[RIGHT],57,1,0x4600101d) &&
        sprite(rect,boxes[PORTRAIT],m->life<=0?97:faces[role],1,0xe5ecffff) &&
        (!icon || sprite(rect,order,icon,1,0xffecffff)) &&
        sprite(rect,boxes[HEALTH],35,fraction(m),0xd1ffdb83) &&
        sprite(rect,label,names[role],1,0xffffffff);
}
