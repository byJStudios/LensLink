#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <cstdio>
#include <string>
#include <cmath>
#include <cstdint>
using Microsoft::WRL::ComPtr;
int main(){
 CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 ComPtr<IMMDeviceEnumerator> e;
 if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&e))))return 1;
 ComPtr<IMMDeviceCollection> c;if(FAILED(e->EnumAudioEndpoints(eCapture,DEVICE_STATE_ACTIVE,&c)))return 2;
 UINT n=0;c->GetCount(&n);
 for(UINT i=0;i<n;i++){
 ComPtr<IMMDevice> dev;ComPtr<IPropertyStore> props;
 if(FAILED(c->Item(i,&dev))||FAILED(dev->OpenPropertyStore(STGM_READ,&props)))continue;
 PROPVARIANT v;PropVariantInit(&v);bool match=false;
 if(SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName,&v))&&v.vt==VT_LPWSTR&&v.pwszVal)
 match=std::wstring(v.pwszVal).find(L"CABLE Output")!=std::wstring::npos&&std::wstring(v.pwszVal).find(L"VB-Audio")!=std::wstring::npos;
 PropVariantClear(&v);if(!match)continue;
 ComPtr<IAudioClient> a;
 HRESULT hr=dev->Activate(__uuidof(IAudioClient),CLSCTX_INPROC_SERVER,nullptr,reinterpret_cast<void**>(a.GetAddressOf()));
 if(FAILED(hr))return 3;
 WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=2;fmt.nSamplesPerSec=48000;
 fmt.wBitsPerSample=16;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=192000;
 hr=a->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,600000,0,&fmt,nullptr);
 if(FAILED(hr)){printf("initialize=%08lx\n",hr);return 4;}
 ComPtr<IAudioCaptureClient> cap;if(FAILED(a->GetService(IID_PPV_ARGS(&cap))))return 5;
 if(FAILED(a->Start()))return 6;
 auto end=GetTickCount64()+3000;
 uint64_t frames=0,nonzero=0;int peak=0;double sum=0;
 while(GetTickCount64()<end){
 UINT32 next=0;if(FAILED(cap->GetNextPacketSize(&next)))break;
 if(!next){Sleep(5);continue;}
 BYTE* bytes=nullptr;UINT32 count=0;DWORD flags=0;
 if(FAILED(cap->GetBuffer(&bytes,&count,&flags,nullptr,nullptr)))break;
 frames+=count;
 if(bytes&&!(flags&AUDCLNT_BUFFERFLAGS_SILENT)){
 auto* p=reinterpret_cast<const int16_t*>(bytes);
 for(UINT32 j=0;j<count*2;j++){int x=p[j];if(x){nonzero++;peak=(std::max)(peak,abs(x));sum+=double(x)*x;}}
 }
 cap->ReleaseBuffer(count);
 }
 a->Stop();
 printf("Capture frames=%llu, nonzero samples=%llu, peak=%d/32768, RMS=%.6f; no audio saved\n",frames,nonzero,peak,frames?sqrt(sum/(frames*2))/32768.0:0.0);
 return frames>96000&&nonzero>0?0:7;
 }return 8;
}
