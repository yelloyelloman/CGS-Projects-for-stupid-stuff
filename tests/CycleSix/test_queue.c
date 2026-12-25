// Isolated UI thread smoke test. No actual game module or handoff.
#define DllMain testDllMain
#include "control.c"
#undef DllMain
#undef NDEBUG
#include <assert.h>

static DWORD WINAPI postTest(void *unused){
    (void)unused;
    assert(GetCurrentThreadId()!=uiThread);
    assert(sendEvent(3));
    return 0;
}
int main(void){
    void **v=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    assert(v&&!installEvent(v));*v=(void*)original;
    DWORD old;assert(VirtualProtect(v,4096,PAGE_READONLY,&old));
    assert(installEvent(v)&&*v==(void*)cycle&&!installEvent(v));
    MEMORY_BASIC_INFORMATION mbi;
    assert(VirtualQuery(v,&mbi,sizeof mbi)&&mbi.Protect==PAGE_READONLY);
    VirtualFree(v,0,MEM_RELEASE);
    HINSTANCE h=GetModuleHandleW(NULL);
    WNDCLASSW c={0};
    c.hInstance=h;c.lpfnWndProc=DefWindowProcW;c.lpszClassName=L"GLOBAL_STORM";
    assert(RegisterClassW(&c));
    HWND w=CreateWindowW(c.lpszClassName,L"Offline control queue",WS_POPUP,0,0,1,1,NULL,NULL,h,NULL);
    uiThread=GetCurrentThreadId();
    assert(w&&gameWindow(w,uiThread)&&!gameWindow(w,uiThread+1));
    assert(!moduleAt(NULL,ROOT L"ConflictGlobal.exe")&&!mission());
    signalId=RegisterWindowMessageW(L"CGSControlSix.Test");
    assert(signalId);
    HHOOK hook=SetWindowsHookExW(WH_GETMESSAGE,receive,NULL,uiThread);
    assert(hook);
    HANDLE workerThread=CreateThread(NULL,0,postTest,NULL,0,NULL);
    assert(workerThread&&WaitForSingleObject(workerThread,2000)==WAIT_OBJECT_0);
    CloseHandle(workerThread);
    assert(pending==3&&!sendEvent(1));
    MSG msg;
    assert(PeekMessageA(&msg,NULL,signalId,signalId,PM_NOREMOVE));
    assert(pending==3&&msg.message==signalId);
    assert(GetMessageA(&msg,NULL,signalId,signalId)>0);
    assert(!pending&&msg.message==WM_NULL&&!busy);
    assert(PostThreadMessageW(uiThread,WM_APP+5,4,5));
    assert(GetMessageA(&msg,NULL,WM_APP+5,WM_APP+5)>0&&msg.message==WM_APP+5&&msg.wParam==4&&msg.lParam==5);
    assert(UnhookWindowsHookEx(hook));DestroyWindow(w);
    puts("PASS separate worker to UI thread, PeekMessage + GetMessage, single dispatch and unrelated message intact");
    return 0;
}
