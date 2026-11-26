// LensLink local PCM render helper. No capture, recording, default-device changes,
// or speaker fallback. It accepts PCM from the authorized Android microphone socket.
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propvarutil.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstdint>
#include <fcntl.h>
#include <io.h>
#include <string>
using Microsoft::WRL::ComPtr;

static HRESULT cable(ComPtr<IMMDevice>& result){
    ComPtr<IMMDeviceEnumerator> e;
    HRESULT hr=CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&e));
    if(FAILED(hr))return hr;
    ComPtr<IMMDeviceCollection> devices;
    hr=e->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&devices);
    if(FAILED(hr))return hr;
    UINT n=0;devices->GetCount(&n);
    for(UINT i=0;i<n;i++){
        ComPtr<IMMDevice> dev;ComPtr<IPropertyStore> props;
        if(FAILED(devices->Item(i,&dev))||FAILED(dev->OpenPropertyStore(STGM_READ,&props)))continue;
        PROPVARIANT v;PropVariantInit(&v);
        if(SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName,&v))&&v.vt==VT_LPWSTR&&v.pwszVal){
            std::wstring name(v.pwszVal);
            if(name.find(L"CABLE Input")!=std::wstring::npos&&name.find(L"VB-Audio")!=std::wstring::npos){
                if(result){PropVariantClear(&v);return HRESULT_FROM_WIN32(ERROR_DUP_NAME);}
                result=dev;
            }
        }
        PropVariantClear(&v);
    }
    return result?S_OK:HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
}
static int run(bool probe){
    ComPtr<IMMDevice> device;HRESULT hr=cable(device);
    if(FAILED(hr)){fprintf(stderr,"VB-CABLE render endpoint unavailable (%08lx)\n",hr);return 3;}
    if(probe){puts("VB-CABLE endpoint present");return 0;}
    ComPtr<IAudioClient> client;
    hr=device->Activate(__uuidof(IAudioClient),CLSCTX_INPROC_SERVER,nullptr,reinterpret_cast<void**>(client.GetAddressOf()));
    if(FAILED(hr))return 4;
    WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=2;fmt.nSamplesPerSec=48000;
    fmt.wBitsPerSample=16;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=192000;
    hr=client->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,600000,0,&fmt,nullptr);
    if(FAILED(hr)){fprintf(stderr,"WASAPI initialize %08lx\n",hr);return 5;}
    ComPtr<IAudioRenderClient> render;
    if(FAILED(client->GetService(IID_PPV_ARGS(&render))))return 6;
    UINT32 capacity=0;if(FAILED(client->GetBufferSize(&capacity))||!capacity)return 7;
    // stdin must be binary: no newline/EOF translation of raw PCM bytes.
    _setmode(_fileno(stdin),_O_BINARY);
    uint8_t bytes[4096];bool started=false;
    while(true){
        size_t n=fread(bytes,1,sizeof(bytes),stdin);
        if(n==0)break;
        if(n%4){client->Stop();return 8;}
        UINT32 frames=UINT32(n/4),offset=0;
        ULONGLONG deadline=GetTickCount64()+500;
        while(frames){
            UINT32 padding=0;
            if(FAILED(client->GetCurrentPadding(&padding))||padding>capacity){client->Stop();return 9;}
            UINT32 take=(frames<capacity-padding)?frames:capacity-padding;
            if(!take){if(GetTickCount64()>deadline){client->Stop();return 10;}Sleep(2);continue;}
            BYTE* dst=nullptr;
            if(FAILED(render->GetBuffer(take,&dst))){client->Stop();return 11;}
            memcpy(dst,bytes+offset,take*4);
            if(FAILED(render->ReleaseBuffer(take,0))){client->Stop();return 12;}
            offset+=take*4;frames-=take;
            if(!started){if(FAILED(client->Start()))return 13;started=true;}
        }
    }
    if(started)client->Stop(); // no backlog after explicit stop
    return 0;
}
int wmain(int argc,wchar_t**argv){
    bool probe=argc==2&&std::wstring(argv[1])==L"--probe";
    if(argc>1&&!probe)return 2;
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(FAILED(hr))return 1;
    int result=run(probe);CoUninitialize();return result;
}
