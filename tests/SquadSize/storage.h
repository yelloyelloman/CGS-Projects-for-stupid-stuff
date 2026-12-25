// Phase 10B. Only the game's own binary fopen/fclose path goes through here.
// All ASI file operations use a separate Win32 handle. Never write a .c4s.
#include <shlobj.h>

#define ARCHIVE GAME_ROOT L"mission01.dat"
#define PRIVATE GAME_ROOT L"Mods\\CGSSquadSize\\"
#define SAVE_BYTES 340520
#define SAVE_SUFFIX L"\\CGSSquadSize"
#define TRACK_LIMIT 8
static const BYTE fourHash[]={0xf4,0xa9,0x3d,0x32,0x27,0x80,0x7d,0xf5,0xd9,0xa6,0xb5,0xdf,0xc8,0x32,0xc8,0x5b,0x6d,0xa5,0x0e,0x98,0xaa,0xe4,0x14,0x07,0x1b,0x80,0x71,0xcf,0xe9,0x44,0x1f,0x7c};
static const BYTE fiveHash[]={0x88,0xe9,0x6d,0x77,0x69,0xb9,0x6f,0x66,0x75,0x6e,0x24,0x26,0x3a,0x0a,0x62,0x5d,0x6a,0xdc,0xd1,0xcd,0x26,0x06,0x6d,0x0f,0x5a,0xa3,0x33,0x87,0x9c,0x91,0xe1,0x26};
static const BYTE missionDll[]={0xc9,0xd1,0x5a,0xb1,0x39,0xeb,0xd0,0x5f,0x9a,0xda,0x33,0x6d,0x37,0x1a,0x26,0xde,0x80,0x51,0x59,0xef,0xe1,0xc5,0xb5,0x7f,0x16,0x50,0xeb,0xfb,0x5e,0x0d,0xe9,0xe6};
static const WCHAR *const alternate[]={PRIVATE L"4\\mission01.dat",PRIVATE L"5\\mission01.dat",PRIVATE L"6\\mission01.dat"};
static WCHAR saveRoot[MAX_PATH],metadata[MAX_PATH];
static char variants[3][MAX_PATH];
static int installed;
static volatile LONG campaign;
static BOOL supported(int n){return n>=4&&n<=6;}
static void selectCampaign(LONG n){
    if(supported(n)){
        InterlockedExchange(&campaign,n);
        record("NEW GAME confirmed squad",n);
    }
}
static BOOL setupSaves(const WCHAR *root){
    // Reserve room for \CGSSquadSize\ + 64 hex digits + .squad and a NUL.
    if(!root||!*root||wcslen(root)+90>=MAX_PATH)return FALSE;
    DWORD attr=GetFileAttributesW(root);
    if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY))return FALSE;
    wcscpy(saveRoot,root);
    wcscpy(metadata,root);
    wcscat(metadata,SAVE_SUFFIX);
    return TRUE;
}
static BOOL personalSaves(void){
    WCHAR path[MAX_PATH];
    if(!SHGetSpecialFolderPathW(NULL,path,CSIDL_PERSONAL,FALSE)||wcslen(path)+30>=MAX_PATH)return FALSE;
    wcscat(path,L"\\Eidos\\ConflictGlobalStorm");
    return setupSaves(path);
}
static int archiveSize(const WCHAR *path){
    WIN32_FILE_ATTRIBUTE_DATA a;
    if(!GetFileAttributesExW(path,GetFileExInfoStandard,&a)||a.nFileSizeHigh)return 0;
    switch(a.nFileSizeLow){
        case 55783721:return matches_digest(path,fourHash)?4:0;
        case 56018817:return matches_digest(path,fiveHash)?5:0;
        case 56254700:return matches_digest(path,missionHash)?6:0;
        default:return 0;
    }
}
static BOOL setupArchives(const WCHAR *const paths[3]){
    installed=archiveSize(ARCHIVE);
    if(!installed||!matches_digest(GAME_ROOT L"Mission01.dll",missionDll))return FALSE;
    for(int i=0;i<3;i++){
        if(archiveSize(paths[i])!=i+4)return FALSE;
        if(!WideCharToMultiByte(CP_ACP,0,paths[i],-1,variants[i],MAX_PATH,NULL,NULL))return FALSE;
        WCHAR round[MAX_PATH];
        if(!MultiByteToWideChar(CP_ACP,0,variants[i],-1,round,MAX_PATH)||wcscmp(round,paths[i]))return FALSE;
    }
    return TRUE;
}
static DWORD get32(const BYTE *d){
    DWORD v;
    memcpy(&v,d,4);
    return v;
}
static int missionNumber(const BYTE *d){
    const char *name=(const char*)d+433;
    if(get32(d+12)!=0x53||_strnicmp(name,"mission",7)||_strnicmp(name+9,".dll",5)||
       name[7]<'0'||name[7]>'9'||name[8]<'0'||name[8]>'9')return 0;
    int n=10*(name[7]-'0')+name[8]-'0';
    return n<=15?n:0;
}
// Conservative legacy heuristic only. The start and order vary across saves.
// Require one uninterrupted group of 812-byte records, the full original team
// and, if present, the consecutive extra IDs. A stray ID is not a soldier.
static int roster01(const BYTE *data){
    const DWORD ids[]={0,1,2,3,364,365};
    int count=0;
    size_t last=0;
    unsigned mask=0;
    for(size_t pos=16384;pos<32768;pos+=4){
        const BYTE *p=data+pos;
        if(get32(p+4)!=1||get32(p+8)!=0||get32(p+12)!=551)continue;
        if(count&&pos!=last+812)return 0;
        int i=0;
        while(i<6&&ids[i]!=get32(p))i++;
        if(i==6||(mask&(1u<<i)))return 0;
        mask|=1u<<i;
        last=pos;
        count++;
    }
    return supported(count)&&mask==(1u<<count)-1?count:0;
}
static BOOL fingerprint(const BYTE *data,WCHAR *path,BYTE *digest){
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    BOOL ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)>=0&&
        BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)>=0&&
        BCryptHashData(hash,(PUCHAR)data,SAVE_BYTES,0)>=0&&
        BCryptFinishHash(hash,digest,32,0)>=0;
    if(hash)BCryptDestroyHash(hash);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    if(!ok||!*metadata)return FALSE;
    wcscpy(path,metadata);wcscat(path,L"\\");
    WCHAR *dst=path+wcslen(path);
    const WCHAR *hex=L"0123456789abcdef";
    for(int i=0;i<32;i++){
        *dst++=hex[digest[i]>>4];
        *dst++=hex[digest[i]&15];
    }
    wcscpy(dst,L".squad");
    return TRUE;
}
static BOOL safeFolder(BOOL create){
    if(!*metadata)return FALSE;
    if(create&&!CreateDirectoryW(metadata,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return FALSE;
    WIN32_FIND_DATAW entry;
    HANDLE found=FindFirstFileW(metadata,&entry);
    if(found==INVALID_HANDLE_VALUE)return FALSE;
    FindClose(found);
    // Allow a cloud sync directory, but never follow a junction or symlink.
    return (entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&
        (!(entry.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||!(entry.dwReserved0&0x20000000));
}
// Fixed record: magic, version, mission, size, its complement, save SHA-256.
static int readTag(const WCHAR *path,const BYTE *digest,int mission){
    if(!safeFolder(FALSE))return 0;
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return 0;
    BYTE b[41];
    DWORD n;
    BOOL good=ReadFile(f,b,sizeof b,&n,NULL)&&n==40&&!memcmp(b,"CGSQ\1",5)&&
        b[5]==mission&&supported(b[6])&&(b[6]^b[7])==255&&!memcmp(b+8,digest,32);
    CloseHandle(f);
    return good?b[6]:0;
}
static BOOL writeTag(const WCHAR *path,const BYTE *digest,int mission,int size){
    if(!supported(size)||!safeFolder(TRUE))return FALSE;
    BYTE b[40]={'C','G','S','Q',1,(BYTE)mission,(BYTE)size,(BYTE)~size};
    memcpy(b+8,digest,32);
    HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)
        return GetLastError()==ERROR_FILE_EXISTS&&readTag(path,digest,mission)==size;
    DWORD n;
    BOOL ok=WriteFile(f,b,sizeof b,&n,NULL)&&n==sizeof b&&FlushFileBuffers(f);
    BOOL closed=CloseHandle(f);
    return ok&&closed&&readTag(path,digest,mission)==size;
}

static int restoreSize(const BYTE *data,int mission){
    WCHAR tag[MAX_PATH];
    BYTE digest[32];
    int saved=fingerprint(data,tag,digest)?readTag(tag,digest,mission):0;
    if(saved){
        record("LOAD matched save metadata, squad",saved);
        return saved;
    }
    int inferred=mission==1?roster01(data):0;
    if(inferred)record("LOAD legacy roster estimate",inferred);
    else record("LOAD unrecognized roster, installed default for mission",mission);
    return inferred;
}
static void saveSize(const BYTE *data,int mission,int size){
    if(!supported(size)){record("SAVE no confirmed squad, skipped mission",mission);return;}
    int detected=mission==1?roster01(data):0;
    if(detected&&detected!=size){
        record("SAVE unexpected roster, skipped metadata. Observed",detected);
        return;
    }
    WCHAR tag[MAX_PATH];
    BYTE digest[32];
    BOOL ok=fingerprint(data,tag,digest)&&writeTag(tag,digest,mission,size);
    record(ok?"SAVE verified sidecar, squad":"SAVE sidecar failed, squad",size);
}

// The executable's fopen passes path, mode and share flags to _fsopen.
// fclose flushes, releases the stream buffer and passes its descriptor to
// _close. The two callbacks preserve the original x86 cdecl return values.
typedef void *(__cdecl *OpenStream)(const char *,const char *,int);
typedef int (__cdecl *CloseDescriptor)(int);
typedef HANDLE (__cdecl *GetHandle)(int);
static OpenStream gameOpen=(OpenStream)0x6a7ee6;
static CloseDescriptor gameClose=(CloseDescriptor)0x6ac911;
static GetHandle gameHandle=(GetHandle)0x6b56c4;
typedef struct {
    HANDLE h;
    int fd;
    int size;
    BOOL writing;
    WCHAR path[MAX_PATH];
} SaveIO;
static SaveIO tracked[TRACK_LIMIT];
static SRWLOCK lock=SRWLOCK_INIT;
static volatile LONG watches;
static BOOL immediateSave(const WCHAR *path){
    const WCHAR *leaf=wcsrchr(path,L'\\');
    return leaf&&leaf-path==(ptrdiff_t)wcslen(saveRoot)&&
        !_wcsnicmp(path,saveRoot,leaf-path)&&wcslen(leaf)>5&&!wcschr(leaf,L':')&&
        !_wcsicmp(path+wcslen(path)-4,L".c4s");
}
static BOOL fullPath(const char *path,WCHAR *out){
    WCHAR wide[MAX_PATH];
    if(!MultiByteToWideChar(CP_ACP,0,path,-1,wide,MAX_PATH))return FALSE;
    DWORD n=GetFullPathNameW(wide,MAX_PATH,out,NULL);
    return n>0&&n<MAX_PATH;
}
static void watch(void *stream,const WCHAR *path,BOOL writing){
    int fd;
    if(!readmem((BYTE*)stream+0x10,&fd,sizeof fd)||fd<0)return;
    HANDLE h=gameHandle(fd);
    if(!h||h==INVALID_HANDLE_VALUE)return;
    SaveIO s={.h=h,.fd=fd,.size=campaign,.writing=writing};
    wcscpy(s.path,path);
    int freeSlot=-1;
    AcquireSRWLockExclusive(&lock);
    for(int i=0;i<TRACK_LIMIT;i++){
        if(tracked[i].h&&tracked[i].fd==fd){freeSlot=i;break;}
        if(!tracked[i].h)freeSlot=i;
    }
    if(freeSlot>=0){
        if(!tracked[freeSlot].h)InterlockedIncrement(&watches);
        tracked[freeSlot]=s;
    }
    ReleaseSRWLockExclusive(&lock);
    if(freeSlot<0)record("SAVE tracking full",TRACK_LIMIT);
}
static BOOL takeWatch(int fd,SaveIO *s){
    if(!watches)return FALSE;
    BOOL found=FALSE;
    AcquireSRWLockExclusive(&lock);
    for(int i=0;i<TRACK_LIMIT;i++){
        if(tracked[i].h&&tracked[i].fd==fd){
            *s=tracked[i];
            tracked[i].h=NULL;
            InterlockedDecrement(&watches);
            found=TRUE;
            break;
        }
    }
    ReleaseSRWLockExclusive(&lock);
    return found;
}
static BOOL sameFile(const BY_HANDLE_FILE_INFORMATION *a,const BY_HANDLE_FILE_INFORMATION *b){
    return a->dwVolumeSerialNumber==b->dwVolumeSerialNumber&&a->nFileIndexHigh==b->nFileIndexHigh&&
        a->nFileIndexLow==b->nFileIndexLow;
}
static BOOL snapshot(const WCHAR *path,const BY_HANDLE_FILE_INFORMATION *ref,BYTE *data){
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    BY_HANDLE_FILE_INFORMATION info;
    DWORD n=0;
    BOOL good=GetFileInformationByHandle(f,&info)&&(!ref||sameFile(&info,ref))&&
        info.nFileSizeLow==SAVE_BYTES&&!info.nFileSizeHigh&&ReadFile(f,data,SAVE_BYTES,&n,NULL)&&n==SAVE_BYTES;
    CloseHandle(f);
    return good;
}
static void completed(const SaveIO *s,const BY_HANDLE_FILE_INFORMATION *ref){
    BYTE *data=HeapAlloc(GetProcessHeap(),0,SAVE_BYTES);
    int mission=data&&snapshot(s->path,ref,data)?missionNumber(data):0;
    if(!mission){
        record("Unrecognized or unavailable save, writing",s->writing);
        if(!s->writing)InterlockedExchange(&campaign,0);
    }else if(s->writing)saveSize(data,mission,s->size);
    else InterlockedExchange(&campaign,restoreSize(data,mission));
    if(data)HeapFree(GetProcessHeap(),0,data);
}
#ifdef MOCK
static BOOL singlePlayer=TRUE;
static BOOL isSolo(void){return singlePlayer;}
#else
static BOOL isSolo(void){
    // The player count has already been reset to zero at archive open.
    // Use the game mode gate preceding mission setup (00425D4B).
    return *(volatile DWORD*)0x6ea200==0;
}
#endif
static void *__cdecl openStream(const char *file,const char *mode,int share){
    if(!active||!file||!mode||!isSolo())return gameOpen(file,mode,share);
    BOOL writing=!strcmp(mode,"wb");
    if(!writing&&strcmp(mode,"rb"))return gameOpen(file,mode,share);
    const char *dot=strrchr(file,'.');
    if(!dot||(_stricmp(dot,".c4s")&&_stricmp(dot,".dat")))return gameOpen(file,mode,share);
    DWORD before=GetLastError();
    WCHAR path[MAX_PATH];
    if(!fullPath(file,path)){SetLastError(before);return gameOpen(file,mode,share);}
    if(!writing&&!_wcsicmp(path,ARCHIVE)){
        int size=campaign;
        const char *route=supported(size)&&size!=installed?variants[size-4]:file;
        SetLastError(before);
        void *f=gameOpen(route,mode,share);
        DWORD err=GetLastError();
        if(!f&&route!=file){
            record("MISSION variant unavailable, reverting to installed. Requested",size);
            InterlockedExchange(&campaign,0);
            SetLastError(before);
            f=gameOpen(file,mode,share);
            err=GetLastError();
            size=0;
        }
        record(f?"MISSION 01 opened, squad":"MISSION 01 open failed, squad",size?size:installed);
        SetLastError(err);
        return f;
    }
    BOOL observe=immediateSave(path);
    SetLastError(before);
    void *f=gameOpen(file,mode,share);
    if(f&&observe){
        DWORD err=GetLastError();
        watch(f,path,writing);
        SetLastError(err);
    }
    return f;
}
static int __cdecl closeDescriptor(int fd){
    SaveIO s;
    if(!takeWatch(fd,&s))return gameClose(fd);
    DWORD before=GetLastError();
    LARGE_INTEGER zero={0},pos={0};
    BY_HANDLE_FILE_INFORMATION info={0};
    BOOL complete=gameHandle(fd)==s.h&&GetFileInformationByHandle(s.h,&info)&&
        info.nFileSizeLow==SAVE_BYTES&&!info.nFileSizeHigh&&
        SetFilePointerEx(s.h,zero,&pos,FILE_CURRENT)&&pos.QuadPart==SAVE_BYTES;
    SetLastError(before);
    int result=gameClose(fd);
    DWORD err=GetLastError();
    if(complete&&result==0&&isSolo())completed(&s,&info);
    else if(s.writing||!complete)record(s.writing?"SAVE skipped incomplete or failed":"LOAD ignored partial read, bytes",s.writing?0:pos.LowPart);
    SetLastError(err);
    return result;
}
