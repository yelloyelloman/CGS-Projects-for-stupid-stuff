#define MOCK
#include "hud_diag.c"
#undef NDEBUG
#include <assert.h>
#ifdef NDEBUG
#error Assertions must be enabled
#endif
static BYTE ui[256],widget[320];
static DWORD TC mockRow(BYTE *p,DWORD i){
    assert(p==widget);
    float pos[]={(float)i+1,60.0f*i};
    memcpy(p+0xbc,pos,8);
    return i!=3;
}
static DWORD TC mockList(BYTE *p,DWORD x,DWORD y,DWORD w,DWORD h,DWORD pass){
    assert(p==widget && x==1 && y==2 && w==3 && h==4 && pass==5);
    for(DWORD i=0;i<5;i++)assert(observeRow(p,i)==(i!=3));
    return 77;
}
static DWORD TC mockAlt(BYTE *p,DWORD arg){
    assert(p==ui && arg==123);return observeList(widget,1,2,3,4,5);
}
static DWORD TC mockOwner(BYTE *p){
    assert(p==ui);assert(observeAlt(p,123)==77);
    return observeList(widget,1,2,3,4,5);
}
int wmain(int argc,WCHAR **argv){
    assert(argc==2 && matches_file(argv[1]) && !matches_file(argv[0]));
    tls=TlsAlloc();assert(tls!=TLS_OUT_OF_INDEXES);
    BYTE *p=widget;memcpy(ui+0x88,&p,4);widget[0x81]=5;
    owner=mockOwner;alternate=mockAlt;list=mockList;row=mockRow;
    void **v=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    assert(v);v[0]=(void*)owner;v[1]=(void*)alternate;
    Change changes[]={{v,(void*)owner,(void*)observeOwner},{v+1,NULL,(void*)observeAlt}};
    DWORD old;assert(VirtualProtect(v,4096,PAGE_READONLY,&old));
    assert(!install(changes,2)&&v[0]==(void*)owner);
    changes[1].from=(void*)alternate;assert(install(changes,2));
    MEMORY_BASIC_INFORMATION info;assert(VirtualQuery(v,&info,sizeof info)&&info.Protect==PAGE_READONLY);
    assert(((Owner)v[0])(ui)==77 && !s.lists);
    enabled=1;
    for(tick=0;tick<1000;tick++)assert(((Owner)v[0])(ui)==77);
    assert(!TlsGetValue(tls)&&s.normal==1000&&s.alt==1000&&s.lists==2000);
    assert(s.matched[1]==1000&&s.matched[2]==1000&&s.unique==1000&&s.repeated==1000);
    assert(s.mask==23&&s.geo==23&&s.rows==10000&&s.accepted==8000&&s.xy[4][1]==240);
    assert(observeList(widget,1,2,3,4,5)==77 && s.matched[0]==1);
    assert(observeRow(widget,5)==1 && s.invalid==1);
    char buf[1024];int k=format(buf,sizeof buf,&s,1000,1000,0);
    assert(k>0 && k<1024 && strstr(buf,"count=5"));puts(buf);
    VirtualFree(v,0,MEM_RELEASE);TlsFree(tls);
    puts("HUD diagnostic mock PASS");return 0;
}
