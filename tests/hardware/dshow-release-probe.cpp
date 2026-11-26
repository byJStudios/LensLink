#include <windows.h>
#include <dshow.h>
#include <wrl/client.h>
#include <cstdio>
#include <atomic>
#include <cstdint>
#include <cwchar>
using Microsoft::WRL::ComPtr;
// Legacy DirectShow sample grabber interfaces, not declared by newer Windows SDKs.
struct __declspec(uuid("0579154A-2B53-4994-B0D0-E773148EFF85")) ISampleGrabberCB: IUnknown{
 virtual HRESULT STDMETHODCALLTYPE SampleCB(double,IMediaSample*)=0;
 virtual HRESULT STDMETHODCALLTYPE BufferCB(double,BYTE*,long)=0;
};
struct __declspec(uuid("6B652FFF-11FE-4fce-92AD-0266B5D7C78F")) ISampleGrabber: IUnknown{
 virtual HRESULT STDMETHODCALLTYPE SetOneShot(BOOL)=0;
 virtual HRESULT STDMETHODCALLTYPE SetMediaType(const AM_MEDIA_TYPE*)=0;
 virtual HRESULT STDMETHODCALLTYPE GetConnectedMediaType(AM_MEDIA_TYPE*)=0;
 virtual HRESULT STDMETHODCALLTYPE SetBufferSamples(BOOL)=0;
 virtual HRESULT STDMETHODCALLTYPE GetCurrentBuffer(long*,long*)=0;
 virtual HRESULT STDMETHODCALLTYPE GetCurrentSample(IMediaSample**)=0;
 virtual HRESULT STDMETHODCALLTYPE SetCallback(ISampleGrabberCB*,long)=0;
};
static const CLSID CLSID_Grabber={0xc1f400a0,0x3f08,0x11d3,{0x9f,0x0b,0x00,0x60,0x08,0x03,0x9e,0x37}};
static const CLSID CLSID_Null={0xc1f400a4,0x3f08,0x11d3,{0x9f,0x0b,0x00,0x60,0x08,0x03,0x9e,0x37}};
struct Counter:ISampleGrabberCB{
 std::atomic<ULONG> refs{1};std::atomic<int> total{0},nonuniform{0},changed{0};uint64_t prev=0;
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void**p)override{if(!p)return E_POINTER;*p=nullptr;if(id==IID_IUnknown||id==__uuidof(ISampleGrabberCB)){*p=static_cast<ISampleGrabberCB*>(this);AddRef();return S_OK;}return E_NOINTERFACE;}
 ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
 ULONG STDMETHODCALLTYPE Release()override{ULONG v=--refs;if(!v)delete this;return v;}
 HRESULT STDMETHODCALLTYPE SampleCB(double,IMediaSample*)override{return E_NOTIMPL;}
 HRESULT STDMETHODCALLTYPE BufferCB(double,BYTE*buf,long n)override{
  if(!buf||n<=0)return S_OK;
  unsigned lo=255,hi=0;uint64_t h=1469598103934665603ULL;
  for(long i=0;i<n;i+=31){unsigned v=buf[i];if(v<lo)lo=v;if(v>hi)hi=v;h^=v;h*=1099511628211ULL;}
  if(hi-lo>10)nonuniform++;if(total&&h!=prev)changed++;prev=h;total++;return S_OK;
 }
};
static HRESULT findLens(ComPtr<IBaseFilter>& filter){
 ComPtr<ICreateDevEnum> de;HRESULT hr=CoCreateInstance(CLSID_SystemDeviceEnum,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&de));if(FAILED(hr))return hr;
 ComPtr<IEnumMoniker> en;hr=de->CreateClassEnumerator(CLSID_VideoInputDeviceCategory,&en,0);if(hr!=S_OK)return E_FAIL;
 IMoniker* raw=nullptr;while(en->Next(1,&raw,nullptr)==S_OK){ComPtr<IMoniker> m;m.Attach(raw);ComPtr<IPropertyBag> b;
 if(SUCCEEDED(m->BindToStorage(nullptr,nullptr,IID_PPV_ARGS(&b)))){VARIANT v;VariantInit(&v);bool match=SUCCEEDED(b->Read(L"FriendlyName",&v,nullptr))&&v.vt==VT_BSTR&&wcscmp(v.bstrVal,L"LensLink Camera")==0;VariantClear(&v);if(match)return m->BindToObject(nullptr,nullptr,IID_PPV_ARGS(&filter));}}
 return E_FAIL;
}
int main(){
 if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 1;
 ComPtr<IBaseFilter> source,grab,nullRenderer;HRESULT hr=findLens(source);printf("DirectShow source: %08lx\n",hr);if(FAILED(hr))return 2;
 ComPtr<IGraphBuilder> graph;hr=CoCreateInstance(CLSID_FilterGraph,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&graph));if(FAILED(hr))return 3;
 ComPtr<ICaptureGraphBuilder2> cap;hr=CoCreateInstance(CLSID_CaptureGraphBuilder2,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&cap));if(FAILED(hr))return 4;
 cap->SetFiltergraph(graph.Get());graph->AddFilter(source.Get(),L"LensLink Camera");
 hr=CoCreateInstance(CLSID_Grabber,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&grab));if(FAILED(hr)){printf("SampleGrabber unavailable: %08lx\n",hr);return 5;}
 hr=CoCreateInstance(CLSID_Null,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&nullRenderer));if(FAILED(hr))return 6;
 graph->AddFilter(grab.Get(),L"Probe");graph->AddFilter(nullRenderer.Get(),L"Null renderer");
 ComPtr<ISampleGrabber> sg;hr=grab.As(&sg);if(FAILED(hr))return 7;
 AM_MEDIA_TYPE mt{};mt.majortype=MEDIATYPE_Video;mt.subtype=MEDIASUBTYPE_RGB24;sg->SetMediaType(&mt);sg->SetOneShot(FALSE);sg->SetBufferSamples(FALSE);
 auto* cb=new Counter;hr=sg->SetCallback(cb,1);if(FAILED(hr))return 8;
 hr=cap->RenderStream(&PIN_CATEGORY_CAPTURE,&MEDIATYPE_Video,source.Get(),grab.Get(),nullRenderer.Get());
 printf("Graph render: %08lx\n",hr);if(FAILED(hr))return 9;
 AM_MEDIA_TYPE connected{};if(SUCCEEDED(sg->GetConnectedMediaType(&connected))){
 if(connected.formattype==FORMAT_VideoInfo&&connected.cbFormat>=sizeof(VIDEOINFOHEADER)){
  auto* vi=reinterpret_cast<VIDEOINFOHEADER*>(connected.pbFormat);
  printf("DirectShow format: %ldx%ld, %lld ticks/frame\n",vi->bmiHeader.biWidth,vi->bmiHeader.biHeight,vi->AvgTimePerFrame);
 }
 if(connected.pbFormat)CoTaskMemFree(connected.pbFormat);if(connected.pUnk)connected.pUnk->Release();
 }
 ComPtr<IMediaControl> ctl;graph.As(&ctl);hr=ctl->Run();printf("Run: %08lx\n",hr);if(FAILED(hr))return 10;
 Sleep(5000);ctl->Stop();sg->SetCallback(nullptr,1);int n=cb->total,valid=cb->nonuniform,changed=cb->changed;
 printf("DirectShow samples=%d nonuniform=%d changed=%d (5 seconds, no recording)\n",n,valid,changed);
 cb->Release();return n>=100&&valid>=n-3&&changed>=n*0.75?0:11;
}
