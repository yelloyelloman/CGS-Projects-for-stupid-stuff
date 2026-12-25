// Smoke-test the staged module in an unrelated process. The worker should exit.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
int wmain(int argc,WCHAR **argv){
    if(argc!=2)return 1;
    HMODULE h=LoadLibraryW(argv[1]);
    if(!h){printf("Load failed %lu\n",GetLastError());return 2;}
    Sleep(2000);
    puts("PASS x86 ASI loaded in unrelated host");
    return 0;
}
