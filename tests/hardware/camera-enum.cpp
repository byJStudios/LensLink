#include <windows.h>
#include <dshow.h>
#include <mfapi.h>
#include <mfidl.h>
#include <cstdio>
int wmain() {
 CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 ICreateDevEnum* de=nullptr; IEnumMoniker* en=nullptr;
 HRESULT hr=CoCreateInstance(CLSID_SystemDeviceEnum,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&de));
 wprintf(L"DirectShow enumeration: %08lx\n",hr);
 if(SUCCEEDED(hr)&&de->CreateClassEnumerator(CLSID_VideoInputDeviceCategory,&en,0)==S_OK){
 IMoniker* m=nullptr;while(en->Next(1,&m,nullptr)==S_OK){IPropertyBag* b=nullptr;if(SUCCEEDED(m->BindToStorage(nullptr,nullptr,IID_PPV_ARGS(&b)))){VARIANT v;VariantInit(&v);if(SUCCEEDED(b->Read(L"FriendlyName",&v,nullptr)))wprintf(L"  %ls\n",v.bstrVal);VariantClear(&v);b->Release();}m->Release();}en->Release();}
 if(de)de->Release();
 hr=MFStartup(MF_VERSION); wprintf(L"MFStartup: %08lx\n",hr);
 if(SUCCEEDED(hr)){IMFAttributes* a=nullptr;IMFActivate** list=nullptr;UINT32 n=0;MFCreateAttributes(&a,1);a->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);hr=MFEnumDeviceSources(a,&list,&n);wprintf(L"Media Foundation: %08lx, %u sources\n",hr,n);for(UINT32 i=0;i<n;++i){WCHAR* s=nullptr;UINT32 len=0;if(SUCCEEDED(list[i]->GetAllocatedString(MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME,&s,&len))){wprintf(L"  %ls\n",s);CoTaskMemFree(s);}list[i]->Release();}CoTaskMemFree(list);a->Release();MFShutdown();}
 CoUninitialize();return 0;
}
