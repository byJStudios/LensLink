//
// Copyright (C) Microsoft Corporation. All rights reserved.
//
#include "pch.h"
#include <vector>
#include <algorithm>
#include <cstring>
#include <chrono>
#include <thread>


HRESULT SimpleFrameGenerator::Initialize(_In_ IMFMediaType* pMediaType)
{
    RETURN_HR_IF_NULL(E_INVALIDARG, pMediaType);

    RETURN_IF_FAILED(pMediaType->GetGUID(MF_MT_SUBTYPE, &m_subType));
    if (m_subType != MFVideoFormat_RGB32 && m_subType != MFVideoFormat_NV12)
    {
        RETURN_HR_MSG(MF_E_UNSUPPORTED_FORMAT, "Unsupported format: %s", winrt::to_hstring(m_subType).data());
    }
    MFGetAttributeSize(pMediaType, MF_MT_FRAME_SIZE, &m_width, &m_height);

    return S_OK;
}

/*:
   Writes to a buffer representing a 2D image.
   Writes a different constant to each line based on row number and current time.
   Assumes top down image, no negative stride and pBuf points to the begnning of the buffer of length len.
   Param:
   pBuf - pointer to beginning of buffer
   pitch - line length in bytes
   len - length of buffer in bytes
*/
HRESULT SimpleFrameGenerator::CreateFrame(
    _Inout_updates_bytes_(len) BYTE* pBuf,
    _In_ DWORD len,
    _In_ LONG pitch,
    _In_ ULONG rgbMask)
{
    if (m_subType == MFVideoFormat_RGB32)
    {
        RETURN_IF_FAILED(_CreateRGB32Frame(pBuf, len, pitch, m_width, m_height, rgbMask));
    }
    else if(m_subType == MFVideoFormat_NV12)
    {
        RETURN_IF_FAILED(CreateNV12(pBuf, len, pitch));
    }
    else
    {
        return MF_E_UNSUPPORTED_FORMAT;
    }

    return S_OK;
}

//////////////////////////////////////////////////
// private

// LensLink local read-only pipe. Do not retain a last image after disconnect.
namespace {
struct WireHeader { uint32_t magic,w,h,bytes; };
constexpr wchar_t PIPE_NAME[]=L"\\\\.\\pipe\\JStudios.LensLink.MF.C21E8B73";
constexpr uint32_t MAGIC=0x4c4c4d46;
bool ReadBounded(HANDLE h,HANDLE event,void* ptr,DWORD bytes,ULONGLONG deadline) {
    auto* p=static_cast<uint8_t*>(ptr);
    while(bytes){
        OVERLAPPED ov{};ov.hEvent=event;ResetEvent(event);
        DWORD n=0,chunk=(std::min<DWORD>)(bytes,1048576u);
        if(!ReadFile(h,p,chunk,&n,&ov)){
            if(GetLastError()!=ERROR_IO_PENDING)return false;
            ULONGLONG now=GetTickCount64();
            DWORD ms=now<deadline?static_cast<DWORD>(deadline-now):0;
            if(WaitForSingleObject(event,ms)!=WAIT_OBJECT_0){
                CancelIoEx(h,&ov);GetOverlappedResult(h,&ov,&n,TRUE);return false;
            }
            if(!GetOverlappedResult(h,&ov,&n,FALSE))return false;
        }
        if(!n)return false;
        p+=n;bytes-=n;
    }
    return true;
}
bool SendRequest(HANDLE pipe,HANDLE event){
    OVERLAPPED ov{};ov.hEvent=event;ResetEvent(event);
    uint8_t b=0x51;DWORD n=0;
    if(!WriteFile(pipe,&b,1,&n,&ov)){
        if(GetLastError()!=ERROR_IO_PENDING)return false;
        if(WaitForSingleObject(event,30)!=WAIT_OBJECT_0){
            CancelIoEx(pipe,&ov);GetOverlappedResult(pipe,&ov,&n,TRUE);return false;
        }
        if(!GetOverlappedResult(pipe,&ov,&n,FALSE))return false;
    }
    return n==1;
}
}
void SimpleFrameGenerator::ClosePipe(){
    if(m_pipe!=INVALID_HANDLE_VALUE){CloseHandle(m_pipe);m_pipe=INVALID_HANDLE_VALUE;}
    if(m_event){CloseHandle(m_event);m_event=nullptr;}
}
bool SimpleFrameGenerator::ReadFrame(UINT32& w,UINT32& h){
    w=h=0;
    for(int attempt=0;attempt<2;attempt++){
        if(m_pipe==INVALID_HANDLE_VALUE){
            m_pipe=CreateFileW(PIPE_NAME,GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
                FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,nullptr);
            if(m_pipe==INVALID_HANDLE_VALUE)return false;
            m_event=CreateEventW(nullptr,TRUE,FALSE,nullptr);
            if(!m_event){ClosePipe();return false;}
        }
        WireHeader header{};
        ULONGLONG deadline=GetTickCount64()+100;
        if(SendRequest(m_pipe,m_event)&&ReadBounded(m_pipe,m_event,&header,sizeof(header),deadline)&&header.magic==MAGIC){
            if(!header.bytes)return false;
            if(header.w>=4&&header.h>=4&&header.w<=3840&&header.h<=2160&&header.bytes==header.w*header.h*3){
                try{m_frame.resize(header.bytes);}catch(...){ClosePipe();return false;}
                if(ReadBounded(m_pipe,m_event,m_frame.data(),header.bytes,deadline)){w=header.w;h=header.h;return true;}
            }
        }
        ClosePipe();
    }
    return false;
}
HRESULT SimpleFrameGenerator::CreateNV12(BYTE* pBuf,DWORD len,LONG pitch){
    const UINT32 w=m_width,h=m_height;
    if(!pBuf||pitch<=0||!w||!h||(w&1)||(h&1)||UINT32(pitch)<w||size_t(pitch)*(h+h/2)>len)return E_INVALIDARG;
    UINT32 sw=0,sh=0;
    bool ok=ReadFrame(sw,sh);
    BYTE* uv=pBuf+size_t(pitch)*h;
    if(!ok){
        for(UINT32 y=0;y<h;y++)memset(pBuf+size_t(y)*pitch,16,w);
        for(UINT32 y=0;y<h/2;y++)memset(uv+size_t(y)*pitch,128,w);
        return S_OK;
    }
    // Direct BGR24 -> limited-range BT.601 NV12, average 2x2 chroma.
    // Avoid RGB32 intermediate and divisions in same-size path.
    for(UINT32 y=0;y<h;y+=2){
        const BYTE* a=m_frame.data()+size_t(y*sh/h)*sw*3;
        const BYTE* b=m_frame.data()+size_t((y+1)*sh/h)*sw*3;
        BYTE* ya=pBuf+size_t(y)*pitch;
        BYTE* yb=ya+pitch;
        BYTE* c=uv+size_t(y/2)*pitch;
        for(UINT32 x=0;x<w;x+=2){
            const BYTE* p0=a+size_t(sw==w?x:x*sw/w)*3;
            const BYTE* p1=a+size_t(sw==w?x+1:(x+1)*sw/w)*3;
            const BYTE* p2=b+size_t(sw==w?x:x*sw/w)*3;
            const BYTE* p3=b+size_t(sw==w?x+1:(x+1)*sw/w)*3;
            auto Y=[](const BYTE* p){return BYTE(((66*p[2]+129*p[1]+25*p[0]+128)>>8)+16);};
            ya[x]=Y(p0);ya[x+1]=Y(p1);yb[x]=Y(p2);yb[x+1]=Y(p3);
            int blue=(p0[0]+p1[0]+p2[0]+p3[0]+2)/4;
            int green=(p0[1]+p1[1]+p2[1]+p3[1]+2)/4;
            int red=(p0[2]+p1[2]+p2[2]+p3[2]+2)/4;
            c[x]=BYTE(((-38*red-74*green+112*blue+128)>>8)+128);
            c[x+1]=BYTE(((112*red-94*green-18*blue+128)>>8)+128);
        }
    }
    return S_OK;
}
HRESULT SimpleFrameGenerator::_CreateRGB32Frame(
    BYTE* pBuf, DWORD len, LONG pitch, DWORD width, DWORD height, ULONG /*rgbMask*/)
{
    if(!pBuf||pitch<=0||width==0||height==0||size_t(pitch)*height>len||size_t(pitch)<size_t(width)*4)
        return E_INVALIDARG;
    UINT32 sw=0,sh=0;
    bool ok=ReadFrame(sw,sh);
    // Privacy: black output if LensLink isn't streaming; never replay a stale frame.
    for(DWORD y=0;y<height;y++){
        BYTE* dst=pBuf+size_t(y)*pitch;
        if(!ok){std::memset(dst,0,size_t(width)*4);continue;}
        const uint8_t* src=m_frame.data()+size_t(y*sh/height)*sw*3;
        for(DWORD x=0;x<width;x++){
            const uint8_t* pix=src+size_t(sw==width?x:x*sw/width)*3;
            dst[4*x]=pix[0];dst[4*x+1]=pix[1];dst[4*x+2]=pix[2];dst[4*x+3]=255;
        }
    }
    return S_OK;
}

//////////////////////////////////////////////////
// pixelFormatConverter

void SimpleFrameGenerator::RGB24ToYUY2(int R, int G, int B, BYTE* pY, BYTE* pU, BYTE* pV)
{
    *pY = ((66 * R + 129 * G + 25 * B + 128) >> 8) + 16;
    *pU = ((-38 * R - 74 * G + 112 * B + 128) >> 8) + 128;
    *pV = ((112 * R - 94 * G - 18 * B + 128) >> 8) + 128;
}

void SimpleFrameGenerator::RGB24ToY(int R, int G, int B, BYTE* pY)
{
    *pY = ((66 * R + 129 * G + 25 * B + 128) >> 8) + 16;
}

void SimpleFrameGenerator::RGB32ToNV12(BYTE RGB1[8], BYTE RGB2[8], BYTE* pY1, BYTE* pY2, BYTE* pUV)
{
    RGB24ToYUY2(RGB1[2], RGB1[1], RGB1[0], pY1, pUV, pUV + 1);
    RGB24ToY(RGB1[6], RGB1[5], RGB1[4], pY1 + 1);
    RGB24ToYUY2(RGB2[2], RGB2[1], RGB2[0], pY2, pUV, pUV + 1);
    RGB24ToY(RGB2[6], RGB2[5], RGB2[4], pY2 + 1);
};

//////////////////////////////////////////////////
// FrameFormatConverter

HRESULT SimpleFrameGenerator::RGB32ToNV12Frame(_Inout_updates_bytes_(len) BYTE* pbBuff, ULONG cbBuff, long stride, UINT width, UINT height, BYTE* pbBuffOut, ULONG cbBuffOut, long strideOut)
{
    do
    {
        RETURN_HR_IF(E_UNEXPECTED, width * 4 * height > cbBuff);
        RETURN_HR_IF(E_UNEXPECTED, width * 1.5 * height > cbBuffOut);
        RETURN_HR_IF_NULL(E_INVALIDARG, pbBuff);

        RETURN_HR_IF_NULL(E_INVALIDARG, pbBuffOut);
        for (DWORD h = 0; h < height - 1; h += 2)
        {
            BYTE* pRGB1 = h * stride + pbBuff;
            BYTE* pRGB2 = (h + 1) * stride + pbBuff;
            BYTE* pY1 = h * strideOut + pbBuffOut;
            BYTE* pY2 = (h + 1) * strideOut + pbBuffOut;
            BYTE* pUV = (h / 2 + height) * strideOut + pbBuffOut;

            for (DWORD w = 0; w < width; w += 2)
            {
                RGB32ToNV12(pRGB1, pRGB2, pY1, pY2, pUV);
                pRGB1 += 8;
                pRGB2 += 8;
                pY1 += 2;
                pY2 += 2;
                pUV += 2;
            }
        }
    } while (FALSE);

    return S_OK;
}
