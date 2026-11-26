// LensLink experimental Media Foundation bridge. Local-only, no recording/network.
// Reads the current user's existing LensLink BGR mapping; never opens the phone.
#include <windows.h>
#include <sddl.h>
#include <mfapi.h>
#include <mfvirtualcamera.h>
#include <cstdio>
#include <cstdint>
#include <vector>
#include <string>
#include <atomic>
#include <thread>
#include <chrono>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;
static constexpr wchar_t PIPE_NAME[]=L"\\\\.\\pipe\\JStudios.LensLink.MF.C21E8B73";
static constexpr wchar_t CLSID_TEXT[]=L"{C21E8B73-D1C6-4D65-9F3F-823B04F6CCB1}";
static constexpr uint32_t MAGIC=0x4c4c4d46;
struct FrameHeader {uint32_t offset; uint16_t w,h; float fps; uint8_t active,version,sender,receiver; uint64_t counter;};
static_assert(sizeof(FrameHeader)==24);
struct WireHeader {uint32_t magic,w,h,bytes;};
static std::atomic<bool> stop{false};
static BOOL WINAPI on_ctrl(DWORD){stop=true;return TRUE;}
struct Handle{HANDLE h=nullptr;explicit Handle(HANDLE x=nullptr):h(x){}~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}operator bool()const{return h&&h!=INVALID_HANDLE_VALUE;}};
static bool snapshot(std::vector<uint8_t>& data,WireHeader& out,uint64_t& counter,uint64_t cachedCounter,bool reuse) {
    out={MAGIC,0,0,0};counter=0;
    Handle mapping(OpenFileMappingW(FILE_MAP_READ,FALSE,L"LensLink Camera/SharedMemory"));
    Handle mutex(OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,L"LensLink Camera/NamedMutex"));
    if(!mapping||!mutex)return false;
    auto* view=static_cast<const uint8_t*>(MapViewOfFile(mapping.h,FILE_MAP_READ,0,0,0));
    if(!view)return false;
    bool ok=false;
    DWORD wait=WaitForSingleObject(mutex.h,30);
    if(wait==WAIT_OBJECT_0||wait==WAIT_ABANDONED){
        MEMORY_BASIC_INFORMATION mbi{};
        if(VirtualQuery(view,&mbi,sizeof(mbi))&&mbi.RegionSize>=sizeof(FrameHeader)){
            auto* h=reinterpret_cast<const FrameHeader*>(view);
            size_t n=size_t(h->w)*h->h*3;
            if(h->active && h->counter && h->w>=4 && h->h>=4 && h->w<=3840 && h->h<=2160 &&
               h->offset>=sizeof(FrameHeader)&&h->offset<=mbi.RegionSize&&n<=mbi.RegionSize-h->offset){
                // Repeated polling of the same producer counter must not copy a full 4K frame.
                if(!reuse||cachedCounter!=h->counter||data.size()!=n)
                    data.assign(view+h->offset,view+h->offset+n);
                counter=h->counter;
                out={MAGIC,h->w,h->h,uint32_t(n)};ok=true;
            }
        }
        ReleaseMutex(mutex.h);
    }
    UnmapViewOfFile(view);
    return ok;
}
static bool bounded_io(HANDLE pipe, HANDLE event, const void* src,DWORD n,HANDLE parent){
    auto* p=static_cast<const uint8_t*>(src);
    while(n&&!stop){
        OVERLAPPED ov{};ov.hEvent=event;ResetEvent(event);
        DWORD done=0;DWORD chunk=(n>1048576u)?1048576u:n;
        if(!WriteFile(pipe,p,chunk,&done,&ov)){
            if(GetLastError()!=ERROR_IO_PENDING)return false;
            HANDLE waits[]={event,parent};
            DWORD w=WaitForMultipleObjects(2,waits,FALSE,200);
            if(w!=WAIT_OBJECT_0){CancelIoEx(pipe,&ov);GetOverlappedResult(pipe,&ov,&done,TRUE);return false;}
            if(!GetOverlappedResult(pipe,&ov,&done,FALSE))return false;
        }
        if(!done)return false;p+=done;n-=done;
    }
    return n==0;
}
static bool request(HANDLE pipe,HANDLE event,HANDLE parent){
    OVERLAPPED ov{};ov.hEvent=event;ResetEvent(event);
    uint8_t b=0;DWORD n=0;
    if(!ReadFile(pipe,&b,1,&n,&ov)){
        if(GetLastError()!=ERROR_IO_PENDING)return false;
        HANDLE waits[]={event,parent};
        if(WaitForMultipleObjects(2,waits,FALSE,500)!=WAIT_OBJECT_0){
            CancelIoEx(pipe,&ov);GetOverlappedResult(pipe,&ov,&n,TRUE);return false;
        }
        if(!GetOverlappedResult(pipe,&ov,&n,FALSE))return false;
    }
    return n==1&&b==0x51;
}
static PSECURITY_DESCRIPTOR pipe_acl(){
    HANDLE token=nullptr;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return nullptr;
    Handle t(token);DWORD n=0;GetTokenInformation(t.h,TokenUser,nullptr,0,&n);
    std::vector<uint8_t> v(n);if(!GetTokenInformation(t.h,TokenUser,v.data(),n,&n))return nullptr;
    LPWSTR sid=nullptr;if(!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(v.data())->User.Sid,&sid))return nullptr;
    // Only the current user, FrameServer service SID and SYSTEM can receive frames.
    std::wstring s=L"D:P(A;;GA;;;SY)(A;;GRGW;;;S-1-5-80-3915894004-2104103821-3047269622-1811662266-774708259)(A;;GA;;;"+std::wstring(sid)+L")";LocalFree(sid);
    PSECURITY_DESCRIPTOR sd=nullptr;
    if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(s.c_str(),SDDL_REVISION_1,&sd,nullptr))return nullptr;
    return sd;
}
int wmain(int argc,wchar_t**argv){
    if(argc!=2){fwprintf(stderr,L"Usage: lenslink-mf-bridge.exe <LensLink PID>\n");return 2;}
    wchar_t* end=nullptr;unsigned long pid=wcstoul(argv[1],&end,10);if(!pid||*end)return 2;
    Handle parent(OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid));if(!parent)return 3;
    wchar_t path[32768];DWORD plen=32768;if(!QueryFullProcessImageNameW(parent.h,0,path,&plen))return 3;
    std::wstring full(path,plen);if(full.size()<12||_wcsicmp(full.c_str()+full.size()-12,L"LensLink.exe"))return 3;
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 4;
    HRESULT hr=MFStartup(MF_VERSION);if(FAILED(hr)){CoUninitialize();return 5;}
    ComPtr<IMFVirtualCamera> cam;
    hr=MFCreateVirtualCamera(MFVirtualCameraType_SoftwareCameraSource,MFVirtualCameraLifetime_Session,MFVirtualCameraAccess_CurrentUser,L"LensLink",CLSID_TEXT,nullptr,0,&cam);
    if(FAILED(hr)){printf("MFCreateVirtualCamera failed %08lx\n",hr);MFShutdown();CoUninitialize();return 6;}
    PSECURITY_DESCRIPTOR sd=pipe_acl();if(!sd)return 7;
    SECURITY_ATTRIBUTES sa{sizeof(sa),sd,FALSE};
    Handle pipe(CreateNamedPipeW(PIPE_NAME,PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|FILE_FLAG_FIRST_PIPE_INSTANCE,PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,1048576,4096,0,&sa));
    LocalFree(sd);if(!pipe){printf("CreateNamedPipe failed %lu\n",GetLastError());return 8;}
    Handle event(CreateEventW(nullptr,TRUE,FALSE,nullptr));if(!event)return 9;
    SetConsoleCtrlHandler(on_ctrl,TRUE);
    hr=cam->Start(nullptr);
    if(FAILED(hr)){printf("MF Start failed %08lx\n",hr);cam.Reset();MFShutdown();CoUninitialize();return 10;}
    printf("MF camera started: session/current user; PID %lu\n",pid);fflush(stdout);
    std::vector<uint8_t> frame;
    Handle timer(CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS));
    auto report=std::chrono::steady_clock::now();
    uint64_t valid=0,distinct=0,requests=0;
    while(!stop&&WaitForSingleObject(parent.h,0)==WAIT_TIMEOUT){
        OVERLAPPED ov{};ov.hEvent=event.h;ResetEvent(event.h);bool connected=false;
        if(ConnectNamedPipe(pipe.h,&ov))connected=true;
        else {DWORD e=GetLastError();if(e==ERROR_PIPE_CONNECTED)connected=true;
            else if(e==ERROR_IO_PENDING){HANDLE waits[]={event.h,parent.h};DWORD w;
                do{w=WaitForMultipleObjects(2,waits,FALSE,100);}while(w==WAIT_TIMEOUT&&!stop);
                DWORD n=0;if(w==WAIT_OBJECT_0)connected=GetOverlappedResult(pipe.h,&ov,&n,FALSE);
                else{CancelIoEx(pipe.h,&ov);GetOverlappedResult(pipe.h,&ov,&n,TRUE);break;}}
            else {printf("ConnectNamedPipe %lu\n",e);break;}
        }
        if(connected){
            uint64_t last=0;
            report=std::chrono::steady_clock::now();requests=valid=distinct=0;
            while(!stop&&WaitForSingleObject(parent.h,0)==WAIT_TIMEOUT&&request(pipe.h,event.h,parent.h)){
                WireHeader h{};uint64_t counter=0;
                snapshot(frame,h,counter,last,last!=0);
                // Align to a new producer frame where possible, without adding an unbounded queue.
                // Keep the latency budget under one 60-fps period including conversion.
                const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(12);
                while(h.bytes&&counter==last&&timer&&std::chrono::steady_clock::now()<deadline){
                    LARGE_INTEGER due{};due.QuadPart=-10000;
                    if(!SetWaitableTimer(timer.h,&due,0,nullptr,nullptr,FALSE))break;
                    if(WaitForSingleObject(timer.h,3)!=WAIT_OBJECT_0)break;
                    snapshot(frame,h,counter,last,true);
                }
                if(!bounded_io(pipe.h,event.h,&h,sizeof(h),parent.h)||(h.bytes&&!bounded_io(pipe.h,event.h,frame.data(),h.bytes,parent.h)))break;
                requests++;
                if(h.bytes){valid++;if(counter!=last)distinct++;}
                last=counter;
                auto now=std::chrono::steady_clock::now();
                double seconds=std::chrono::duration<double>(now-report).count();
                if(seconds>=2){
                    printf("MF transport: %.2f samples/s, %.2f valid/s, %.2f new producer counters/s\n",requests/seconds,valid/seconds,distinct/seconds);
                    fflush(stdout);requests=valid=distinct=0;report=now;
                }
            }
        }
        DisconnectNamedPipe(pipe.h);
    }
    cam->Stop();cam->Remove();cam.Reset();MFShutdown();CoUninitialize();
    puts("MF camera stopped");return 0;
}
