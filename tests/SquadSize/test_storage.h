// Test doubles for the host CRT. Execute against disposable files only.
#include <io.h>
static struct { BYTE padding[16]; int fd; } stream;
static FILE *current;
static char opened[MAX_PATH];
static BOOL rejectVariant;
static void *__cdecl fakeOpen(const char *file,const char *mode,int share){
    assert(!current&&share==0x40);
    assert(strlen(file)<MAX_PATH);
    strcpy(opened,file);
    if(rejectVariant&&strstr(file,"CGSSquadSize"))return NULL;
    if(_stricmp(file+strlen(file)-4,".c4s"))return &stream;
    current=fopen(file,mode);
    if(!current)return NULL;
    stream.fd=_fileno(current);
    return &stream;
}
static HANDLE __cdecl fakeHandle(int fd){return (HANDLE)_get_osfhandle(fd);}
static int __cdecl fakeClose(int fd){
    assert(current&&fd==stream.fd);
    int result=fclose(current);
    current=NULL;
    return result;
}
static void fixture(BYTE *d,int size){
    memset(d,0,SAVE_BYTES);
    d[12]=0x53;
    memcpy(d+433,"mission01.dll",14);
    const DWORD ids[]={3,0,1,2,364,365};
    for(int i=0;i<size;i++){
        DWORD row[]={ids[i],1,0,551};
        memcpy(d+21084+812*i,row,sizeof row);
    }
}
static void checkRoster(const char *path,int size){
    FILE *file=fopen(path,"rb");
    DWORD row[3];
    assert(file&&!fseek(file,518*12,SEEK_SET)&&fread(row,4,3,file)==3);
    assert(row[0]==1514887051&&row[2]<240000&&!fseek(file,(long)row[1],SEEK_SET));
    char *text=malloc(row[2]+1);
    assert(text&&fread(text,1,row[2],file)==row[2]&&!fclose(file));
    text[row[2]]=0;
    const char *names[]={"Sherman","Conners","Jones","Bradley","Bradley","Bradley"};
    const int ids[]={0,1,2,3,364,365};
    for(int i=0;i<6;i++){
        char token[48];
        snprintf(token,sizeof token,"\"%s\" 1 %d \"",names[i],ids[i]);
        char *hit=strstr(text,token);
        assert((hit!=NULL)==(i<size)&&(!hit||!strstr(hit+1,token)));
    }
    free(text);
}
static void checkRoutes(void){
    assert(openStream("Mission01.dat","rb",0x40));
    assert(!strcmp(opened,campaign==installed?"Mission01.dat":variants[campaign-4]));
    checkRoster(opened,campaign);
    assert(openStream("mission02.dat","rb",0x40)&&!strcmp(opened,"mission02.dat"));
    assert(openStream("mission01.dat","wb",0x40)&&!strcmp(opened,"mission01.dat"));
    assert(openStream("other\\mission01.dat","rb",0x40)&&!strcmp(opened,"other\\mission01.dat"));
    singlePlayer=FALSE;
    assert(openStream("mission01.dat","rb",0x40)&&!strcmp(opened,"mission01.dat"));
    singlePlayer=TRUE;
}
static void transfer(const char *file,BYTE *data,BOOL write,int length){
    assert(openStream(file,write?"wb":"rb",0x40));
    assert(watches==1);
    if(write){
        assert(fwrite(data,1,length,current)==(size_t)length);
        assert(fflush(current)==0);
    }else assert(fread(data,1,length,current)==(size_t)length);
    assert(!closeDescriptor(stream.fd)&&!watches);
}
static void storageTests(const WCHAR *staged){
    WCHAR four[MAX_PATH],five[MAX_PATH],six[MAX_PATH],work[MAX_PATH];
    assert(swprintf(four,MAX_PATH,L"%ls\\4\\mission01.dat",staged)>0);
    assert(swprintf(five,MAX_PATH,L"%ls\\5\\mission01.dat",staged)>0);
    assert(swprintf(six,MAX_PATH,L"%ls\\6\\mission01.dat",staged)>0);
    const WCHAR *valid[]={four,five,six},*swapped[]={five,four,six};
    assert(personalSaves());
    assert(!setupArchives(swapped));
    assert(setupArchives(valid));
    assert(archiveSize(GAME_ROOT L"catalog.dat")==0);
    assert(wcscmp(alternate[0],alternate[1]));
    assert(GetCurrentDirectoryW(MAX_PATH,work));
    assert(CreateDirectoryW(L"fixtures",NULL)&&SetCurrentDirectoryW(L"fixtures"));
    WCHAR root[MAX_PATH];assert(GetCurrentDirectoryW(MAX_PATH,root)&&setupSaves(root));
    gameOpen=fakeOpen;gameClose=fakeClose;gameHandle=fakeHandle;
    BYTE *data=malloc(SAVE_BYTES),*copy=malloc(SAVE_BYTES);assert(data&&copy);
    BYTE digest[32];WCHAR path[MAX_PATH];
    const char *slot="test slot.c4s";
    // Read the actual selected DAT directory in read-only mode. Never send writes to it.
    assert(SetCurrentDirectoryW(GAME_ROOT));
    for(int i=4;i<=6;i++){selectCampaign(i);checkRoutes();}
    selectCampaign(installed==4?5:4);rejectVariant=TRUE;
    assert(openStream("mission01.dat","rb",0x40)&&!strcmp(opened,"mission01.dat")&&!campaign);
    rejectVariant=FALSE;
    assert(SetCurrentDirectoryW(root));
    for(int i=4;i<=6;i++){
        fixture(data,i);
        assert(roster01(data)==i);
        data[21084+812]=3;assert(!roster01(data));
        fixture(data,i);
        data[21084+12]=0;assert(!roster01(data));
        fixture(data,0); // No detectable roster. Recovery must use the sidecar.
        data[128]=(BYTE)i;
        selectCampaign(i);
        transfer(slot,data,TRUE,SAVE_BYTES);
        assert(fingerprint(data,path,digest)&&readTag(path,digest,1)==i);
        assert(!readTag(path,digest,2));
        assert(!writeTag(path,digest,1,i==6?5:6));
        assert(writeTag(path,digest,1,i));
        assert(snapshot(L"test slot.c4s",NULL,copy)&&!memcmp(copy,data,SAVE_BYTES));
        campaign=i==4?6:4;transfer(slot,copy,FALSE,4096);assert(campaign==(i==4?6:4));
        campaign=0;
        assert(MoveFileA(slot,"renamed.C4S"));
        transfer("renamed.C4S",copy,FALSE,SAVE_BYTES);
        assert(campaign==i&&!memcmp(copy,data,SAVE_BYTES));
        assert(MoveFileA("renamed.C4S",slot));
    }
    // A reused name without matching bytes must not get the old sidecar.
    fixture(data,5);data[128]=42;selectCampaign(6);
    transfer(slot,data,TRUE,SAVE_BYTES);
    assert(fingerprint(data,path,digest)&&!readTag(path,digest,1));
    transfer(slot,copy,FALSE,SAVE_BYTES);assert(campaign==5);
    fixture(data,0);data[128]=77;campaign=0;
    transfer(slot,data,TRUE,SAVE_BYTES);
    selectCampaign(5);transfer(slot,copy,FALSE,SAVE_BYTES);assert(!campaign);
    fixture(data,0);data[128]=81;data[441]='4';
    assert(missionNumber(data)==4);selectCampaign(5);
    transfer(slot,data,TRUE,SAVE_BYTES);
    campaign=0;transfer(slot,copy,FALSE,SAVE_BYTES);assert(campaign==5);
    assert(fingerprint(data,path,digest));
    FILE *bad=_wfopen(path,L"wb");assert(bad&&fwrite("bad",1,3,bad)==3&&!fclose(bad));
    transfer(slot,copy,FALSE,SAVE_BYTES);assert(campaign==0);
    selectCampaign(4);transfer(slot,data,TRUE,1024);assert(!readTag(path,digest,4));
    fixture(data,6);data[12]=0;
    transfer(slot,data,TRUE,SAVE_BYTES);transfer(slot,copy,FALSE,SAVE_BYTES);
    assert(!campaign);
    assert(CreateDirectoryW(L"outside",NULL));
    assert(openStream("outside\\x.c4s","wb",0x40)&&!watches);
    assert(!closeDescriptor(stream.fd));
    free(data);free(copy);
    assert(SetCurrentDirectoryW(work));
    puts("PASS private variants, actual DAT roster for each route, save round trips 4/5/6, rename, overwrite, legacy, corruption, partial IO, fallback");
}

static void readOnlySaves(void){
    assert(personalSaves());
    WCHAR pattern[MAX_PATH];wcscpy(pattern,saveRoot);wcscat(pattern,L"\\*.c4s");
    WIN32_FIND_DATAW item;
    HANDLE dir=FindFirstFileW(pattern,&item);
    if(dir==INVALID_HANDLE_VALUE)return;
    int total=0;
    do{
        WCHAR path[MAX_PATH];
        if(swprintf(path,MAX_PATH,L"%ls\\%ls",saveRoot,item.cFileName)<0)continue;
        BYTE *data=malloc(SAVE_BYTES);assert(data);
        if(snapshot(path,NULL,data)){
            int mission=missionNumber(data);
            printf("Read-only save check: mission %d, estimated legacy size %d\n",mission,mission==1?roster01(data):0);
            total++;
        }
        free(data);
    }while(FindNextFileW(dir,&item));
    FindClose(dir);
    printf("Read-only save samples %d\n",total);
}
