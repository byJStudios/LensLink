#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstdint>
#include <cwchar>
#include <cstdlib>
using Microsoft::WRL::ComPtr;
int wmain(int argc,wchar_t**argv){
 if(argc!=5)return 10;
 UINT32 wantW=wcstoul(argv[1],nullptr,10),wantH=wcstoul(argv[2],nullptr,10),wantFPS=wcstoul(argv[3],nullptr,10),seconds=wcstoul(argv[4],nullptr,10);
 if(!wantW||!wantH||!wantFPS||seconds<2||seconds>300)return 11;
 CoInitializeEx(nullptr,COINIT_MULTITHREADED);HRESULT hr=MFStartup(MF_VERSION);
 if(FAILED(hr))return 1;
 ComPtr<IMFAttributes> attrs;MFCreateAttributes(&attrs,1);attrs->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);
 IMFActivate** list=nullptr;UINT32 n=0;hr=MFEnumDeviceSources(attrs.Get(),&list,&n);if(FAILED(hr))return 2;
 ComPtr<IMFMediaSource> source;
 for(UINT32 i=0;i<n;++i){WCHAR* s=nullptr;UINT32 len=0;if(SUCCEEDED(list[i]->GetAllocatedString(MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME,&s,&len))){if(wcsstr(s,L"LensLink") && !wcsstr(s,L"LensLink HD")){wprintf(L"Activating %ls\n",s);hr=list[i]->ActivateObject(IID_PPV_ARGS(&source));printf("activate HRESULT=%08lx\n",hr);}CoTaskMemFree(s);}list[i]->Release();}
 CoTaskMemFree(list);if(!source)return 3;
 ComPtr<IMFSourceReader> reader;hr=MFCreateSourceReaderFromMediaSource(source.Get(),nullptr,&reader);printf("reader HRESULT=%08lx\n",hr);if(FAILED(hr))return 4;
 for(DWORD i=0;;i++){ComPtr<IMFMediaType> m;if(FAILED(reader->GetNativeMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,i,&m)))break;UINT32 w=0,h=0,n=0,d=0;GUID g{};MFGetAttributeSize(m.Get(),MF_MT_FRAME_SIZE,&w,&h);MFGetAttributeRatio(m.Get(),MF_MT_FRAME_RATE,&n,&d);m->GetGUID(MF_MT_SUBTYPE,&g);if(w==wantW&&h==wantH&&n==wantFPS&&d==1&&g==MFVideoFormat_NV12){hr=reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,nullptr,m.Get());printf("Set requested mode HRESULT=%08lx\n",hr);if(FAILED(hr))return 6;break;}} ComPtr<IMFMediaType> type;hr=reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,&type);
 UINT32 w=0,h=0;GUID subtype{};if(SUCCEEDED(hr)){MFGetAttributeSize(type.Get(),MF_MT_FRAME_SIZE,&w,&h);type->GetGUID(MF_MT_SUBTYPE,&subtype);}
 UINT32 rateN=0,rateD=0;if(type)MFGetAttributeRatio(type.Get(),MF_MT_FRAME_RATE,&rateN,&rateD);
 printf("Current format %ux%u %u/%u subtype=%08lx\n",w,h,rateN,rateD,subtype.Data1);fflush(stdout);
 if(w!=wantW||h!=wantH||rateN!=wantFPS||rateD!=1||subtype!=MFVideoFormat_NV12)return 12;
 int count=0,nonuniform=0,changed=0;uint64_t prev=0;auto begin=GetTickCount64();uint64_t first=0,last=0;
 for(UINT32 i=0;i<wantFPS*seconds+1;i++){
  ComPtr<IMFSample> sample;DWORD stream=0,flags=0;LONGLONG ts=0;
  hr=reader->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM,0,&stream,&flags,&ts,&sample);
  if(FAILED(hr)){printf("ReadSample HRESULT=%08lx flags=%lu\n",hr,flags);break;}if(!sample){printf("No sample flags=%lu\n",flags);continue;}
  ComPtr<IMFMediaBuffer> buf; if(FAILED(sample->ConvertToContiguousBuffer(&buf)))continue;
  BYTE* bytes=nullptr;DWORD len=0;if(FAILED(buf->Lock(&bytes,nullptr,&len)))continue;
  // No images saved. Inspect only luma/bytes to verify nonuniform, changing frame content.
  uint64_t hash=1469598103934665603ULL;unsigned lo=255,hi=0;DWORD limit=len;
  if(subtype==MFVideoFormat_NV12&&uint64_t(w)*h<len)limit=w*h;
  for(DWORD j=0;j<limit;j+=17){unsigned v=bytes[j];if(v<lo)lo=v;if(v>hi)hi=v;hash^=v;hash*=1099511628211ULL;}
  buf->Unlock();if(hi-lo>10)nonuniform++;if(count&&hash!=prev)changed++;prev=hash;count++;if(count==1)first=GetTickCount64();last=GetTickCount64();
  if(count==1)printf("First sample bytes=%lu spread=%u\n",len,hi-lo);
 }
 printf("samples=%d nonuniform=%d changed=%d elapsed_ms=%llu\n",count,nonuniform,changed,GetTickCount64()-begin);
 printf("steady FPS=%.2f\n",last>first?(count-1)*1000.0/(last-first):0.0);reader.Reset();source->Shutdown();source.Reset();MFShutdown();CoUninitialize();
 double actual=last>first?(count-1)*1000.0/(last-first):0;
 return count>=int(wantFPS*seconds)-2 && nonuniform>=count-2 && changed>=count*0.75 && actual>=wantFPS*0.95 && actual<=wantFPS*1.05?0:5;
}
