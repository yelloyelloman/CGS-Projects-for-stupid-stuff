#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <string.h>

_Static_assert(sizeof(void *) == 4, "Build for Win32 x86");
static const BYTE identity[32] = {
    0xb2,0x31,0xc9,0x1b,0x87,0xbe,0x14,0x51,0x60,0xd9,0xe0,0x6b,0xf8,0xc8,0x89,0x32,
    0x9c,0x2a,0x1f,0x6a,0xd3,0xca,0x35,0x23,0x4d,0xf8,0x9a,0x45,0x4b,0x28,0xb8,0xbd
};

static BOOL matches_digest(const WCHAR *path,const BYTE *expected) {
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
        match = memcmp(digest,expected,sizeof digest) == 0;
done:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(f);
    return match;
}

#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <stdarg.h>
#define TC __attribute__((thiscall))


#include "control.h"
#define ROOT L"D:\\Games\\CGSMPS\\Conflict Global Terror\\"
static const BYTE missionHash[]={0x6d,0x9c,0x27,0x4e,0xcd,0x3e,0xf0,0x39,0x23,0x24,0x4c,0x2e,0x37,0xb3,0xaf,0xbb,0x23,0x22,0x84,0x50,0x0f,0x8f,0xf2,0x91,0x68,0xa1,0x5b,0x0b,0x3c,0xd2,0xaf,0x28};
#ifdef CGS_SQUAD_SIZE
#include "../SquadSize/mission_check.h"
#else
static BOOL supportedMissionSet(void){return matches_digest(ROOT L"mission01.dat",missionHash);}
#endif
static const BYTE dllHash[]={0xC9,0xD1,0x5A,0xB1,0x39,0xEB,0xD0,0x5F,0x9A,0xDA,0x33,0x6D,0x37,0x1A,0x26,0xDE,0x80,0x51,0x59,0xEF,0xE1,0xC5,0xB5,0x7F,0x16,0x50,0xEB,0xFB,0x5E,0x0D,0xE9,0xE6};
static const struct {DWORD va;BYTE bytes[12];} signatures[]={
    {0x422210,{0x83,0xec,0x0c,0x53,0x56,0x57,0x8b,0x7c,0x24,0x1c,0x33,0xdb}},
    {0x422330,{0x89,0xbe,0x48,0x04,0x00,0x00,0x89,0xb7,0xa0,0x03,0x00,0x00}},
    {0x423114,{0x57,0x8b,0xce,0xe8,0xf4,0xf0,0xff,0xff,0x8b,0xcf,0xe8,0x1d}},
    {0x422f60,{0x83,0xec,0x0c,0x56,0x8b,0xf1,0x8b,0x8e,0x48,0x04,0x00,0x00}},
    {0x48a020,{0x0f,0xb6,0x41,0x15,0x0f,0xbe,0x15,0x9c,0x84,0x71,0x00,0x3b}},
    {0x48c040,{0x0f,0xb6,0x41,0x15,0xff,0x25,0x10,0xd5,0x17,0x01,0x00,0x83}},
    {0x437b10,{0xff,0x15,0xd0,0x02,0x6c,0x00,0x85,0xc0,0x74,0x34,0x6a,0x00}},
    {0x5061e4,{0x8b,0x8f,0x88,0x00,0x00,0x00,0xe8,0x21,0x08,0xff,0xff,0x8b}},
    {0x4f6c52,{0x0f,0xbe,0x4e,0x7e,0x8b,0x94,0x8e,0xdc,0x00,0x00,0x00,0x8b}},
    {0x4f6c63,{0x52,0xe8,0xf7,0xc2,0xf2,0xff,0xb8,0x01,0x00,0x00,0x00,0x5e}},
    {0x4f6b50,{0x8b,0x44,0x24,0x04,0x83,0xec,0x24,0x83,0xf8,0x1e,0x56,0x8b}},
    {0x5a1f70,{0x53,0x8a,0x5c,0x24,0x08,0x56,0x8b,0xf1,0x8a,0x86,0x81,0x00}},
    {0x59f6ae,{0x8b,0x06,0x56,0x57,0xff,0x50,0x1c,0x85,0xc0,0x75,0x16,0x8b}},
    {0x4f6d50,{0x8b,0x44,0x24,0x04,0x8b,0x84,0x81,0xdc,0x00,0x00,0x00,0x8a}},
    {0x5a20d4,{0x6a,0x17,0x8b,0xce,0xe8,0xc3,0xd5,0xff,0xff,0x8b,0x06,0x5f}},
    {0x5a21de,{0x6a,0x18,0x8b,0xce,0xe8,0xb9,0xd4,0xff,0xff,0x8b,0x16,0x5f}},
};
static BOOL baseline(void){
    return matches_digest(ROOT L"ConflictGlobal.exe",identity) &&
        supportedMissionSet() &&
        matches_digest(ROOT L"Mission01.dll",dllHash);
}
#ifndef MOCK
static const Native engine={(Predicate)0x48c040,(Predicate)0x48a020,(Request)0x422f60};
static BOOL intact(void){
    for(unsigned j=0;j<sizeof signatures/sizeof *signatures;j++){
        BYTE bytes[12];
        if(!GET(signatures[j].va,0,bytes)||memcmp(bytes,signatures[j].bytes,12))return FALSE;
    }
    return TRUE;
}
static BOOL moduleAt(HMODULE h,const WCHAR *name){
    WCHAR path[MAX_PATH];
    DWORD n=GetModuleFileNameW(h,path,MAX_PATH);
    return n && n<MAX_PATH && !lstrcmpiW(path,name);
}
static BOOL mission(void){
    HMODULE m=GetModuleHandleW(L"Mission01.dll");
    return m && moduleAt(m,ROOT L"Mission01.dll");
}
static HANDLE logfile;
static volatile LONG messages;
static void record(const char *fmt,...){
    if(InterlockedIncrement(&messages)>600)return;
    char line[368];DWORD count;
    int n=snprintf(line,sizeof line,"%lu PID=%lu tid=%lu ",GetTickCount(),GetCurrentProcessId(),GetCurrentThreadId());
    if(n<=0||n>90)return;
    va_list args;
    va_start(args,fmt);
    int k=vsnprintf(line+n,sizeof line-n-3,fmt,args);
    va_end(args);
    if(k<0 || k>=(int)sizeof line-n-3)return;
    memcpy(line+n+k,"\r\n",2);
    WriteFile(logfile,line,(DWORD)(n+k+2),&count,NULL);
}
static const char *inspect(Snapshot *s){
    Globals g;
    if(!mission())return "Mission01.dll absent";
    if(!intact())return "signature mismatch";
    if(!GET(0x72fbc4,0,g.count)||!GET(0x72fb9c,0,g.ui)||!GET(0x8de7c0,0,g.manager)||
       !GET(0x71849c,0,g.side)||!GET(0x6ea200,0,g.mode))return "globals";
    return snapshot(&g,s);
}

static Toggle toggle={-1,-1};
static int monitor=-1;
static DWORD since;
static unsigned phase;
static void onKey(DWORD now){
    Snapshot s;
    const char *why=inspect(&s);
    if(why){record("SKIP %s",why);return;}
    if(toggle.requested!=s.leader)toggle=(Toggle){-1,-1};
    int i=-1;
    why=choose(&s,&toggle,&i);
    if(why){
        record("SKIP %s leader=%lu extra=%lu target=%ld hp=%.1f flags=%02X",why,ids[s.leader],
            ids[s.extra],i<0?-1L:(LONG)ids[i],i<0?0:s.members[i].hp,i<0?0:s.members[i].flags);
        return;
    }
    record("REQUEST from=%lu extra=%lu target=%lu hp=%.1f flags=%02X state=%lu selected=%u",
        ids[s.leader],ids[s.extra],ids[i],s.members[i].hp,s.members[i].flags,s.members[i].state,s.selected);
    Outcome o={0};
    why=attempt(&s,i,&toggle,&engine,&o);
    if(why){record("SKIP %s",why);return;}
    record("RETURN target=%lu eax=%lu reciprocal=%d",ids[i],o.result,o.paired);
    monitor=i;since=now;phase=0;
}
static void verifyLater(DWORD now){
    if(monitor<0||now-since<(phase?2000u:300u))return;
    Snapshot s;
    const char *why=inspect(&s);
    if(why)record("CHECK +%lu ms unavailable %s",now-since,why);
    else{
        record("CHECK +%lu ms expected=%lu actual=%lu reciprocal=%d selected=%u extra=%lu",
            now-since,ids[monitor],ids[s.leader],s.leader==monitor,s.selected,ids[s.extra]);
        if(s.leader!=toggle.requested)toggle=(Toggle){-1,-1};
    }
    if(++phase>=2)monitor=-1;
}

static Key key;
static volatile LONG busy;
static BOOL held(int vk){return (GetAsyncKeyState(vk)&0x8000)!=0;}
static BOOL gameWindow(HWND hwnd,DWORD tid){
    WCHAR cls[64];DWORD pid=0;
    return hwnd && GetWindowThreadProcessId(hwnd,&pid)==tid&&pid==GetCurrentProcessId()&&
        GetClassNameW(hwnd,cls,64)&&!lstrcmpiW(cls,L"GLOBAL_STORM")&&!IsIconic(hwnd);
}

// Windows dispatches this private message hook only on the game's UI thread.
// The worker polls the chord and queues a short-lived request, never unit pointers.
static UINT signalId;
static DWORD uiThread;
static volatile LONG pending;
static volatile LONG observing;
typedef DWORD (TC *Event)(DWORD,DWORD,DWORD);
typedef BYTE (TC *SelectRow)(DWORD,int,int);
typedef int (TC *RowAllowed)(DWORD,int);
static Event original=(Event)0x4f6b50;
static SelectRow selectRow=(SelectRow)0x5a1f70;
static RowAllowed allowed=(RowAllowed)0x4f6d50;
static volatile LONG enabled;
static DWORD TC cycle(DWORD widget,DWORD ev,DWORD sender){
    if(!enabled || (ev!=0x17 && ev!=0x18) || sender!=widget ||
       GetCurrentThreadId()!=uiThread || InterlockedCompareExchange(&busy,1,0))
        return original(widget,ev,sender);
    Snapshot s;
    DWORD result=1;
    const char *why=inspect(&s);
    if(why||widget!=s.widget||s.selected>=5){
        record("PASS event=%lx reason=%s",ev,why?why:"widget");
        goto forward;
    }
    unsigned mask=0;
    for(int j=0;j<5;j++){
        Member *m=&s.members[s.order[j]];
        if((m->flags&2)&&m->hp>0&&allowed(widget,j))mask|=1u<<j;
    }
    int row=-1;
    int action=route(&s,ev,mask,&row);
    record("CYCLE event=%lx from=%lu native=%u mask=%02X path=%d",ev,ids[s.leader],s.selected,mask,action);
    if(action==ENTER){
        Toggle next={-1,-1};
        int i=-1;
        Outcome o={0};
        why=choose(&s,&next,&i);
        if(!why)why=attempt(&s,i,&next,&engine,&o);
        if(why){record("PASS extra unavailable %s",why);goto forward;}
        record("EXTRA id=%lu eax=%lu reciprocal=%d",ids[i],o.result,o.paired);
        if(o.paired){
            toggle=next;
            monitor=i;since=GetTickCount();phase=0;
            InterlockedExchange(&observing,1);
            goto done;
        }
        // Only let the original event proceed if control definitely stayed put.
        DWORD current;
        if(!GET(s.player,0x448,current)||current!=s.members[s.leader].address)goto done;
    }else if(action==EXIT_EXTRA){
        BYTE selected=selectRow(widget,row,ev==0x18);
        if(selected>=5){record("STOP invalid return slot");goto done;}
        record("REJOIN row=%u target=%lu",selected,ids[s.order[selected]]);
    }
forward:
    result=original(widget,ev,sender);
    if(!why && widget==s.widget){
        DWORD p,id;
        if(GET(s.player,0x448,p)&&GET(p,8,id)){
            record("NATIVE leader=%lu",id);
            if(id!=ids[s.extra])toggle=(Toggle){-1,-1};
        }
    }
done:
    InterlockedExchange(&busy,0);
    return result;
}
static BOOL installEvent(void *volatile *slot){
    DWORD old,tmp;
    if(*slot!=(void*)original||!VirtualProtect((void*)slot,4,PAGE_READWRITE,&old))return FALSE;
    BOOL ok=InterlockedCompareExchangePointer(slot,(void*)cycle,(void*)original)==(void*)original;
    if(!VirtualProtect((void*)slot,4,old,&tmp)){
        if(ok)InterlockedCompareExchangePointer(slot,(void*)original,(void*)cycle);
        VirtualProtect((void*)slot,4,old,&tmp);
        return FALSE;
    }
    return ok;
}
static LRESULT CALLBACK receive(int code,WPARAM remove,LPARAM param){
    if(code==HC_ACTION && remove==PM_REMOVE && param && GetCurrentThreadId()==uiThread){
        MSG *msg=(MSG*)param;
        if(!msg->hwnd && msg->message==signalId && msg->wParam &&
           InterlockedCompareExchange(&pending,0,(LONG)msg->wParam)==(LONG)msg->wParam){
            DWORD queued=(DWORD)msg->lParam,now=GetTickCount();
            LONG action=(LONG)msg->wParam;
            msg->message=WM_NULL;msg->lParam=0;msg->wParam=0;
            if(!InterlockedCompareExchange(&busy,1,0)){
                if(now-queued>350||!gameWindow(GetForegroundWindow(),uiThread)){
                    if(action==1)record("SKIP stale request or focus lost");
                }else if(action==1){
                    onKey(now);
                }else if(action==2){
                    verifyLater(now);
                }else if(action==4){
                    Snapshot s;
                    const char *reason=inspect(&s);
                    if(reason)record("Early mission sample: %s",reason);
                    else record("READY leader=%lu extra=%lu",ids[s.leader],ids[s.extra]);
                }else if(action==3){
                    toggle=(Toggle){-1,-1};monitor=-1;
                }
                InterlockedExchange(&observing,monitor>=0);
                InterlockedExchange(&busy,0);
            }
        }
    }
    return CallNextHookEx(NULL,code,remove,param);
}
static BOOL sendEvent(LONG action){
    if(InterlockedCompareExchange(&pending,action,0))return FALSE;
    if(PostThreadMessageW(uiThread,signalId,action,GetTickCount()))return TRUE;
    InterlockedExchange(&pending,0);
    return FALSE;
}
static DWORD WINAPI worker(void *module){
    if(GetModuleHandleW(NULL)!=(HMODULE)0x400000||
       !moduleAt(NULL,ROOT L"ConflictGlobal.exe"))return 0;
    WCHAR path[MAX_PATH];
    DWORD n=GetModuleFileNameW(module,path,MAX_PATH);
    if(!n||n>=MAX_PATH-4)return 1;
    lstrcatW(path,L".log");
    logfile=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    LARGE_INTEGER bytes;
    if(logfile==INVALID_HANDLE_VALUE)return 1;
    if(!GetFileSizeEx(logfile,&bytes)||bytes.QuadPart>2097152){CloseHandle(logfile);return 1;}
    Sleep(1500);
    if(!baseline()||!intact()){record("SKIP host, mission hashes or signatures");goto stop;}
    signalId=RegisterWindowMessageW(L"CGSControlSix.Phase8A.6b4417c9");
    if(!signalId){record("SKIP message registration");goto stop;}
    for(int i=0;i<1200;i++){
        HWND w=GetForegroundWindow();
        DWORD tid=GetWindowThreadProcessId(w,NULL);
        if(tid && gameWindow(w,tid)){uiThread=tid;break;}
        Sleep(100);
    }
    if(!uiThread){record("SKIP no foreground game window");goto stop;}
    HHOOK hook=SetWindowsHookExW(WH_GETMESSAGE,receive,NULL,uiThread);
    if(!hook){record("SKIP thread callback error=%lu",GetLastError());goto stop;}
    if(!installEvent((void*volatile*)0x6cc9b4)){
        record("SKIP cycle slot, hotkey only");
    }else InterlockedExchange(&enabled,1);
    record("ACTIVE Phase 8B cycle=%ld Ctrl+F7 window thread=%lu",enabled,uiThread);
    BOOL wasMission=FALSE;
    DWORD check=0,posted=0;
    BOOL ready=FALSE;
    for(;;){
        Sleep(20);
        DWORD now=GetTickCount();
        BOOL fg=gameWindow(GetForegroundWindow(),uiThread);
        BOOL chord=edge(&key,fg,held(VK_CONTROL)&&!held(VK_MENU)&&!held(VK_SHIFT),held(VK_F7),now);
        if(chord){
            if(!sendEvent(1))record("SKIP busy or message unavailable");
            else{posted=now;record("QUEUED Ctrl+F7");}
        }
        if(posted && now-posted>500){
            if(pending==1)record("WAIT window thread has not consumed message");
            posted=0;
        }
        if(now-check<100)continue;
        check=now;
        BOOL current=mission();
        if(current!=wasMission){
            if(!current && !sendEvent(3))continue;
            wasMission=current;
            record("Mission01 loaded=%d",current);
        }
        if(fg && observing && current && !pending)sendEvent(2);
        if(current && !ready && fg && !pending && !observing){
            // Request a single read-only readiness sample on the UI thread.
            if(sendEvent(4))ready=TRUE;
        }
        if(!current)ready=FALSE;
    }
stop:
    CloseHandle(logfile);return 1;
}

BOOL WINAPI DllMain(HINSTANCE self,DWORD why,LPVOID reserved){
    (void)reserved;
    if(why==DLL_PROCESS_ATTACH){
        HMODULE pinned;
        DisableThreadLibraryCalls(self);
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            (LPCWSTR)self,&pinned))return FALSE;
        HANDLE h=CreateThread(NULL,0,worker,self,0,NULL);
        if(!h)return FALSE;
        CloseHandle(h);
    }
    return TRUE;
}

#endif
