#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <string.h>

_Static_assert(sizeof(void *) == 4, "Build for Win32 x86");
static const BYTE identity[32] = {
    0xb2,0x31,0xc9,0x1b,0x87,0xbe,0x14,0x51,0x60,0xd9,0xe0,0x6b,0xf8,0xc8,0x89,0x32,
    0x9c,0x2a,0x1f,0x6a,0xd3,0xca,0x35,0x23,0x4d,0xf8,0x9a,0x45,0x4b,0x28,0xb8,0xbd
};

static BOOL matches_file(const WCHAR *path) {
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
        match = memcmp(digest,identity,sizeof digest) == 0;
done:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(f);
    return match;
}


#include <stdint.h>
#include <stdio.h>
#include <stddef.h>

static HANDLE logfile = INVALID_HANDLE_VALUE;
static volatile LONG busy, events;
static void note(const char *message) {
    if (logfile == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    char line[384];
    int n=snprintf(line,sizeof line,"%04u-%02u-%02u %02u:%02u:%02u PID %lu %s\r\n",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId(),message);
    DWORD done;
    if (n>0 && (size_t)n<sizeof line) WriteFile(logfile,line,(DWORD)n,&done,NULL);
}

static DWORD word_at(const BYTE *ptr) {
    DWORD value;
    memcpy(&value,ptr,sizeof value);
    return value;
}


typedef void (__attribute__((thiscall)) *Group)(BYTE *);
typedef BYTE *(__attribute__((thiscall)) *Leader)(BYTE *);
typedef int (__attribute__((thiscall)) *Predicate)(BYTE *);
Group native_group;
static Predicate down,side;
static volatile LONG active;

static BOOL readable(const void *ptr,size_t len) {
    MEMORY_BASIC_INFORMATION info;
    return ptr && VirtualQuery(ptr,&info,sizeof info) &&
        info.State==MEM_COMMIT && !(info.Protect&(PAGE_GUARD|PAGE_NOACCESS)) &&
        (uintptr_t)ptr-(uintptr_t)info.BaseAddress+len<=info.RegionSize;
}

static BYTE *pointer(const BYTE *p) { return (BYTE *)(uintptr_t)word_at(p); }

// Mirror the individual Follow test at 004FEAF3. The vtable method takes ECX only.
static BOOL follows(BYTE *unit,BYTE *leader) {
    Leader current=(Leader)(uintptr_t)word_at(pointer(unit)+0x90);
    return current(unit)==leader && word_at(unit+0x360)==2;
}

__attribute__((used,noinline)) void __cdecl repair(BYTE *leader,BYTE *ui) {
    if (!active || InterlockedCompareExchange(&busy,1,0)) return;
    BYTE *team[4], *widget, *player, *miss=NULL;
    unsigned n=0, present=0;
    const char *why="SKIPPED invalid HUD or player";
    char line[240];
    if (!readable(ui,0x8c)) goto done;
    player=pointer(ui+0x7c);
    widget=pointer(ui+0x88);
    if (!readable(player,0x44c) || pointer(player+0x448)!=leader ||
        !readable(leader,0xfa0) || !readable(widget,0xf0)) goto done;
    why="SKIPPED requires five visible soldiers";
    if (widget[0x81]!=5) goto done;
    why="SKIPPED invalid or ineligible team";
    for (int i=0;i<5;i++) {
        BYTE *u=pointer(widget+0xdc+4*i);
        if (u==leader) {present++; continue;}
        if (n==4 || !readable(u,0xfa0) || !readable(pointer(u),0x94) ||
            !word_at(pointer(u)+0x90) || !(u[0xd7c]&1) || (u[0xf9a]&4) ||
            (word_at(u+0xc)&0x1000) || !(word_at(u+0x13c)&0x7fffffff) ||
            u[0x15]!=leader[0x15] || side(u)!=side(leader) || down(u)!=0) goto done;
        for (unsigned j=0;j<n;j++) if (team[j]==u) goto done;
        team[n++]=u;
    }
    if (present!=1 || n!=4) goto done;
    // 0049870B writes the follower's leader before 004CC660 tries to
    // register the reverse link. A successful forward link alone is insufficient.
    unsigned mask=0, reverse=0, ordinary=0;
    for (unsigned j=0;j<4;j++) {
        if (follows(team[j],leader)) mask |= 1u<<j;
        if (pointer(team[j]+0x6c8)==leader) reverse |= 1u<<j;
    }
    BYTE *slots[4];
    for (unsigned i=0;i<4;i++) {
        slots[i]=pointer(leader+0x6e8+4*i);
        if (i<3) for(unsigned j=0;j<4;j++)
            if (slots[i]==team[j]) ordinary |= 1u<<j;
    }
    const char *status="SKIP membership";
    if (slots[3]) status="SKIP fourth occupied";
    else if (mask!=15 || reverse!=15) status="SKIP forward link";
    else if (ordinary==7 || ordinary==11 || ordinary==13 || ordinary==14) {
        for(unsigned j=0;j<4;j++) if (!(ordinary&(1u<<j))) miss=team[j];
        MEMORY_BASIC_INFORMATION mem;
        BYTE *p=leader+0x6f4;
        if (!miss || ((uintptr_t)p&3) || !VirtualQuery(p,&mem,sizeof mem) ||
            !(mem.Protect & (PAGE_READWRITE|PAGE_WRITECOPY)) ||
            (mem.Protect & PAGE_GUARD)) {
            status="SKIP permissions";
        } else if (pointer(leader+0x6e8)!=slots[0] ||
                   pointer(leader+0x6ec)!=slots[1] || pointer(leader+0x6f0)!=slots[2] ||
                   pointer(miss+0x6c8)!=leader || !follows(miss,leader)) {
            status="SKIP changed";
        } else {
            // Same pointer store as 004CC682, but only into an empty slot.
            // Native removal 004CC6D0 searches all four. Never retain pointers.
            status=InterlockedCompareExchangePointer((PVOID volatile *)p,miss,NULL)==NULL ?
                "REGISTERED" : "SKIP race";
        }
    }
    snprintf(line,sizeof line,"%s leader=%lu team=%lu,%lu,%lu,%lu follow=%X owner=%X first3=%X fourthWasOccupied=%d candidate=%lu",
        status,word_at(leader+8),word_at(team[0]+8),word_at(team[1]+8),
        word_at(team[2]+8),word_at(team[3]+8),mask,reverse,ordinary,slots[3]!=NULL,
        miss ? word_at(miss+8) : 0);
    why=line;
done:
    if (InterlockedIncrement(&events)<=96) note(why);
    InterlockedExchange(&busy,0);
}

// Both original calls use EBX as leader and ESI as UI context.
// Preserve the original routine's return state across the post-call check.
__attribute__((naked)) static void route(void) {
    __asm__ volatile(
        "call *_native_group\n\t"
        "pushfl\n\t"
        "pushal\n\t"
        "movl %esp, %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $528, %esp\n\t"
        "fxsave 16(%esp)\n\t"
        "fninit\n\t"
        "movl %ebx, (%esp)\n\t"
        "movl %esi, 4(%esp)\n\t"
        "call _repair\n\t"
        "fxrstor 16(%esp)\n\t"
        "movl %ebp, %esp\n\t"
        "popal\n\t"
        "popfl\n\t"
        "ret\n\t");
}

static const BYTE expected[2][8]={
    {0x00,0xe8,0xc2,0x19,0xfa,0xff,0xe9,0xe5},
    {0xeb,0x05,0xe8,0x21,0x16,0xfa,0xff,0x8b}
};
// Both aligned words are on the same page. Change only the two rel32 operands.
static const char *install(BYTE *page) {
    BYTE *sites[2]={page+0xae8,page+0xe88};
    LONG64 old[2], dst[2];
    for (int i=0;i<2;i++) {
        if (memcmp(sites[i],expected[i],8)) return "SKIPPED call site mismatch";
        memcpy(&old[i],expected[i],8);
        dst[i]=old[i];
        DWORD delta=(DWORD)(uintptr_t)route-(DWORD)(uintptr_t)(sites[i]+6+i);
        memcpy((BYTE *)&dst[i]+2+i,&delta,4);
    }
    DWORD prot,tmp;
    if (!VirtualProtect(page,4096,PAGE_EXECUTE_READWRITE,&prot)) return "SKIPPED permissions";
    int changed=0;
    for (;changed<2;changed++)
        if (InterlockedCompareExchange64((volatile LONG64 *)sites[changed],
            dst[changed],old[changed])!=old[changed]) break;
    if (changed==2 && FlushInstructionCache(GetCurrentProcess(),page,4096) &&
        VirtualProtect(page,4096,prot,&tmp)) {
        InterlockedExchange(&active,1);
        return "APPLIED FollowFour v2 - group Follow and All Follow/Halt";
    }
    BOOL ok=TRUE;
    while (changed>0) {
        int i=--changed;
        if (InterlockedCompareExchange64((volatile LONG64 *)sites[i],old[i],dst[i])!=dst[i]) ok=FALSE;
    }
    if (!FlushInstructionCache(GetCurrentProcess(),page,4096)) ok=FALSE;
    if (!VirtualProtect(page,4096,prot,&tmp)) ok=FALSE;
    return ok ? "FAILED rolled back" : "ERROR exit game";
}
#ifndef FOLLOW_TEST
static const char *activate(void) {
    WCHAR path[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL,path,MAX_PATH);
    const WCHAR *file;
    if (!n || n >= MAX_PATH || !(file=wcsrchr(path,L'\\')) ||
        lstrcmpiW(file+1,L"ConflictGlobal.exe") || !matches_file(path))
        return "SKIPPED - wrong executable name, SHA-256 or file read failed";
    BYTE *base = (BYTE *)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
    if (!base || dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 ||
        dos->e_lfanew > 4096) return "SKIPPED - DOS header";
    IMAGE_NT_HEADERS32 *nt = (IMAGE_NT_HEADERS32 *)(base+dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
        nt->OptionalHeader.ImageBase != 0x400000 || nt->OptionalHeader.SizeOfImage != 0xf9d000 ||
        nt->FileHeader.TimeDateStamp != 0x43032523) return "SKIPPED - PE metadata";

    if ((uintptr_t)base!=0x400000) return "SKIPPED unexpected image base";
    if (GetModuleHandleW(L"CGSFollowFour.asi")) return "SKIPPED remove FollowFour v1 and restart";
    if (memcmp(base+0xcc6a9,"\x83\xf8\x03\x72\xf2",5) ||
        memcmp(base+0xcc682,"\x89\xb1\xf4\x06\x00\x00",6))
        return "SKIPPED follower registration mismatch";
    if (GetModuleHandleW(L"CGSAdvanceCap3.asi")) return "SKIPPED remove Cap3 and restart";
    if (!IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE) ||
        !IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE_DOUBLE))
        return "SKIPPED unsupported CPU";

    BYTE *page=base+0xfe000;
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(page,&info,sizeof info) || info.State!=MEM_COMMIT ||
        info.AllocationBase!=base || info.Type!=MEM_IMAGE ||
        !(info.Protect & (PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)) ||
        (info.Protect & PAGE_GUARD)) return "SKIPPED code page";
    if (memcmp(base+0xa04b0,"\xff\x25\xd0\xed\x17\x01",6) ||
        memcmp(base+0x8c040,"\x0f\xb6\x41\x15\xff\x25",6) ||
        memcmp(base+0x8a020,"\x0f\xb6\x41\x15\x0f\xbe",6))
        return "SKIPPED helper mismatch";
    native_group=(Group)(base+0xa04b0);
    down=(Predicate)(base+0x8c040);
    side=(Predicate)(base+0x8a020);
    return install(page);
}
static DWORD WINAPI initialize(void *module) {
    WCHAR path[MAX_PATH];
    DWORD n=GetModuleFileNameW((HMODULE)module,path,MAX_PATH);
    if (!n || n>=MAX_PATH-4) return 1;
    lstrcatW(path,L".log");
    logfile=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,
                       OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (logfile==INVALID_HANDLE_VALUE) return 1;
    note(activate());
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID reserved) {
    (void)reserved;
    if (reason==DLL_PROCESS_ATTACH) {
        HMODULE pinned;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)self,&pinned)) return FALSE;
        DisableThreadLibraryCalls(self);
        HANDLE worker=CreateThread(NULL,0,initialize,self,0,NULL);
        if (!worker) return FALSE;
        CloseHandle(worker);
    }
    return TRUE;
}
#endif
