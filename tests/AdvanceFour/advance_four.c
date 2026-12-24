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

// The 8-byte aligned site contains cmp al,1 / jne +18 / first 4 bytes of mov.
// Reproduce the MOV for count one and resume at +10 decimal, or +28 otherwise.
static const BYTE original[] = {
    0x3c,0x01,0x75,0x18,0x8b,0x15,0xdc,0xf5,0x71,0x00,0x52,0x8b,0xcb,
    0xe8,0xee,0xf6,0xff,0xff,0x5f,0x5e,0x5b,0x81,0xc4,0xd4,0,0,0,0xc3,
    0x8d,0x83,0xbc,0x04,0,0
};
static const BYTE cap[] = {0x3c,4,0x73,0x5c,0x8b,0x8b,0x48,4,0,0,0x3b,0xf1,0x74,0x4b};
static const BYTE individual[] = {0xff,0x25,0x68,0xd9,0x17,0x01};
typedef struct { BYTE count, pad[3]; BYTE *unit[4]; } Roster;
_Static_assert(offsetof(Roster,unit)==4, "x86 roster layout");
typedef void (__attribute__((thiscall)) *Order)(BYTE *, BYTE *);
volatile Roster *roster;
static Order give_one;
static HANDLE logfile = INVALID_HANDLE_VALUE;
static volatile LONG busy, events;
void *resume_one, *resume_other;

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

// Synchronous on the game's order thread, never a second roster traversal.
__attribute__((used,noinline)) void __cdecl split_four(BYTE *player) {
    if (InterlockedCompareExchange(&busy,1,0)) return;
    BYTE *units[4];
    DWORD ids[4];
    const char *result = "SKIPPED inconsistent roster or action";
    if (!player || roster->count!=4) goto done;
    BYTE count=player[0x4b4];
    if (!count || count>8 || word_at(player+0x4d0+8*(player[0x4b5]%count))!=10)
        goto done;
    for (int i=0;i<4;i++) {
        units[i]=roster->unit[i];
        if (!units[i] || (uintptr_t)units[i]==word_at(player+0x448)) goto done;
        for (int j=0;j<i;j++) if (units[i]==units[j]) goto done;
        ids[i]=word_at(units[i]+8);
    }
    // The original one-recipient path uses ECX=player and one callee-popped argument.
    give_one(player,units[3]);
    result = "WARNING roster changed during individual call";
    if (roster->count!=4) goto done;
    for (int i=0;i<4;i++) if (roster->unit[i]!=units[i]) goto done;
    roster->count=3;
    if (InterlockedIncrement(&events)<=64) {
        char msg[192];
        snprintf(msg,sizeof msg,"SPLIT action=10 group=%lu,%lu,%lu individual=%lu call returned",
                 ids[0],ids[1],ids[2],ids[3]);
        note(msg);
    }
    InterlockedExchange(&busy,0);
    return;
done:
    if (InterlockedIncrement(&events)<=64) note(result);
    InterlockedExchange(&busy,0);
}

// Count four originally continues at 4224CC. That block reloads EAX with LEA.
// Preserve the incoming machine state around C, then reproduce the original CMP.
__attribute__((naked)) static void route(void) {
    __asm__ volatile(
        "cmpb $4, %al\n\t"
        "jne 1f\n\t"
        "pushal\n\t"
        "movl %esp, %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $528, %esp\n\t"
        "fxsave 16(%esp)\n\t"
        "fninit\n\t"
        "movl %ebx, (%esp)\n\t"
        "call _split_four\n\t"
        "fxrstor 16(%esp)\n\t"
        "movl %ebp, %esp\n\t"
        "popal\n\t"
        "1: cmpb $1, %al\n\t"
        "jne 2f\n\t"
        "movl _roster, %edx\n\t"
        "movl 4(%edx), %edx\n\t"
        "jmp *_resume_one\n\t"
        "2: jmp *_resume_other\n\t"
    );
}

static const char *install(BYTE *site) {
    if (((uintptr_t)site & 7) || memcmp(site,original,sizeof original))
        return "SKIPPED site mismatch";
    BYTE code[8];
    memcpy(code,original,8);
    code[0]=0xe9;
    DWORD delta=(DWORD)(uintptr_t)route-(DWORD)(uintptr_t)(site+5);
    memcpy(code+1,&delta,4);
    // Byte +4 is also the start of the original MOV, so the one-unit path
    // must reproduce that entire load in the bridge and resume at +10.
    resume_one=site+10;
    resume_other=site+28;
    LONG64 before,after;
    memcpy(&before,original,8);
    memcpy(&after,code,8);
    DWORD old,tmp;
    if (!VirtualProtect(site,8,PAGE_EXECUTE_READWRITE,&old)) return "SKIPPED permissions";
    volatile LONG64 *target=(volatile LONG64 *)site;
    if (InterlockedCompareExchange64(target,after,before)!=before) {
        if (!VirtualProtect(site,8,old,&tmp)) return "ERROR permissions, exit game";
        return "SKIPPED concurrent modification";
    }
    if (FlushInstructionCache(GetCurrentProcess(),site,8) && VirtualProtect(site,8,old,&tmp))
        return "APPLIED AdvanceFour v1 - four collected -> individual fourth + native three";
    BOOL reverted=InterlockedCompareExchange64(target,before,after)==after;
    BOOL flushed=FlushInstructionCache(GetCurrentProcess(),site,8);
    BOOL restored=VirtualProtect(site,8,old,&tmp);
    return reverted && flushed && restored ? "FAILED rolled back" : "ERROR exit game";
}

#ifndef FOUR_TEST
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
    if (GetModuleHandleW(L"CGSAdvanceCap3.asi")) return "SKIPPED remove Cap3 and restart";
    if (!IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE) ||
        !IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE_DOUBLE))
        return "SKIPPED unsupported CPU";
    BYTE *site=base+0x224b0;
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(site,&info,sizeof info) || info.State!=MEM_COMMIT ||
        info.AllocationBase!=base || info.Type!=MEM_IMAGE ||
        !(info.Protect & (PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)) ||
        (info.Protect & PAGE_GUARD)) return "SKIPPED code page";
    if (memcmp(base+0x22450,cap,sizeof cap)) return "SKIPPED cap mismatch - disable Cap3";
    if (memcmp(base+0x21bb0,individual,sizeof individual)) return "SKIPPED individual entry mismatch";
    roster=(volatile Roster *)(base+0x31f5d8);
    give_one=(Order)(base+0x21bb0);
    return install(site);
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
