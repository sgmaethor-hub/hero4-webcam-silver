// SPDX-License-Identifier: GPL-2.0
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>
#include "../windows-probe/video.h"

using Microsoft::WRL::ComPtr;
constexpr DWORD streamId = static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
constexpr UINT refresh = WM_APP + 1;
constexpr UINT finished = WM_APP + 2;
static FILE* report = nullptr;
static bool testing = false;
static std::wstring folder;
static HWND windowHandle = nullptr;
static std::atomic<bool> stop{false};
static std::atomic<ULONGLONG> lastFrame{0};
static std::atomic<unsigned long> decoded{0};
static std::mutex pixelsLock;
static std::vector<uint32_t> front;
static UINT32 pictureWidth=0, pictureHeight=0;

static void logLine(const char* fmt, ...) {
    va_list ap;
    va_start(ap,fmt);
    char text[512];
    vsnprintf(text,sizeof text,fmt,ap);
    va_end(ap);
    if (report) { fprintf(report,"%s\n",text); fflush(report); }
}

struct Failure { const char* stage; HRESULT code; };

static void check(const char* stage, HRESULT hr) {
    if (FAILED(hr)) throw Failure{stage,hr};
}

struct Camera {
    IMFActivate** list = nullptr;
    UINT32 count = 0;
    ComPtr<IMFActivate> active;
    ComPtr<IMFMediaSource> source;

    void open() {
        ComPtr<IMFAttributes> attrs;
        check("MFCreateAttributes",MFCreateAttributes(&attrs,1));
        check("Video sources",attrs->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,
                                             MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID));
        check("MFEnumDeviceSources",MFEnumDeviceSources(attrs.Get(),&list,&count));
        unsigned matches = 0;
        for (UINT32 i=0; i<count; ++i) {
            WCHAR* path = nullptr;
            UINT32 length = 0;
            if (SUCCEEDED(list[i]->GetAllocatedString(
                    MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK,&path,&length))) {
                if (path && h4::matches(path)) { ++matches; active=list[i]; }
                CoTaskMemFree(path);
            }
        }
        logLine("MI_02 matches=%u",matches);
        if (matches!=1) throw Failure{"MI_02",HRESULT_FROM_WIN32(ERROR_NOT_FOUND)};
        check("ActivateObject",active->ActivateObject(IID_PPV_ARGS(&source)));
    }
    ~Camera() {
        if (source && active) active->ShutdownObject();
        for (UINT32 i=0; i<count; ++i) list[i]->Release();
        CoTaskMemFree(list);
    }
};

// BT.709, limited range, as reported by the HERO4 capture pin.
static inline uint32_t sat(int x) {
    return static_cast<uint32_t>(std::clamp(x>>8,0,255));
}

static void convert(const BYTE* data, size_t pitch, UINT32 rows, UINT32 w, UINT32 h,
                    std::vector<uint32_t>& image) {
    image.resize(static_cast<size_t>(w)*h);
    const BYTE* uv = data + pitch*rows;
    for (UINT32 y=0;y<h;++y) {
        const BYTE* luma=data + y*pitch;
        const BYTE* chroma=uv + (y/2)*pitch;
        uint32_t* out=image.data() + static_cast<size_t>(y)*w;
        for (UINT32 x=0;x<w;x+=2) {
            const int u=chroma[x]-128, v=chroma[x+1]-128;
            const int r=459*v, g=-55*u-136*v, b=541*u;
            for (UINT32 j=0;j<2;++j) {
                int l=298*(luma[x+j]-16)+128;
                out[x+j]=(sat(l+r)<<16) | (sat(l+g)<<8) | sat(l+b);
            }
        }
    }
}

struct Format {
    UINT32 w=0, h=0, pitch=0;
    void read(IMFSourceReader* reader,UINT32 width,UINT32 height) {
        ComPtr<IMFMediaType> out;
        check("GetCurrentMediaType",reader->GetCurrentMediaType(streamId,&out));
        GUID subtype{};
        check("Output subtype",out->GetGUID(MF_MT_SUBTYPE,&subtype));
        check("Output size",MFGetAttributeSize(out.Get(),MF_MT_FRAME_SIZE,&w,&h));
        pitch=MFGetAttributeUINT32(out.Get(),MF_MT_DEFAULT_STRIDE,w);
        logLine("Output subtype=%08lX size=%ux%u stride=%u",subtype.Data1,w,h,pitch);
        if (subtype!=MFVideoFormat_NV12 || w!=width || (h!=height && !(height==1080 && h==1088))
            || pitch<w || pitch>16384) throw Failure{"NV12 format",MF_E_INVALIDMEDIATYPE};
    }
};

static void configure(IMFSourceReader* reader,UINT32 width,UINT32 height) {
    ComPtr<IMFMediaType> selected;
    for (DWORD i=0; i<128; ++i) {
        ComPtr<IMFMediaType> t;
        HRESULT hr=reader->GetNativeMediaType(streamId,i,&t);
        if (hr==MF_E_NO_MORE_TYPES) break;
        check("GetNativeMediaType",hr);
        GUID type{};
        UINT32 w=0,h=0;
        if (FAILED(t->GetGUID(MF_MT_SUBTYPE,&type)) || type!=MFVideoFormat_H264) continue;
        if (SUCCEEDED(MFGetAttributeSize(t.Get(),MF_MT_FRAME_SIZE,&w,&h)) && w==width && h==height)
            selected=t;
    }
    if (!selected) throw Failure{"H264 format",MF_E_INVALIDMEDIATYPE};
    check("Select H264",reader->SetCurrentMediaType(streamId,nullptr,selected.Get()));
    ComPtr<IMFMediaType> nv12;
    check("Create NV12",MFCreateMediaType(&nv12));
    check("Video",nv12->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
    check("NV12",nv12->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_NV12));
    check("NV12 dimensions",MFSetAttributeSize(nv12.Get(),MF_MT_FRAME_SIZE,width,height));
    check("H264 -> NV12",reader->SetCurrentMediaType(streamId,nullptr,nv12.Get()));
    check("Select video stream",reader->SetStreamSelection(streamId,TRUE));
}

static void decode(UINT32 width,UINT32 height) {
    Camera camera;
    ComPtr<IMFSourceReader> reader;
    logLine("H264 %ux%u",width,height);
    if (testing) {
        auto path=folder+L"fixtures\\"+std::to_wstring(width)+L"x"+std::to_wstring(height)+L".mp4";
        check("Test source",MFCreateSourceReaderFromURL(path.c_str(),nullptr,&reader));
    } else {
        camera.open();
        check("SourceReader",MFCreateSourceReaderFromMediaSource(camera.source.Get(),nullptr,&reader));
    }
    configure(reader.Get(),width,height);
    Format fmt;
    fmt.read(reader.Get(),width,height);
    std::vector<BYTE> packed;
    std::vector<uint32_t> back;
    unsigned long count=0;
    unsigned long ticks=0;
    ULONGLONG then=GetTickCount64();
    while (!stop.load()) {
        ComPtr<IMFSample> sample;
        DWORD flags=0;
        check("ReadSample",reader->ReadSample(streamId,0,nullptr,&flags,nullptr,&sample));
        if (flags & MF_SOURCE_READERF_ERROR) throw Failure{"Reader flag",E_FAIL};
        if (flags & MF_SOURCE_READERF_STREAMTICK) ++ticks;
        if (flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) fmt.read(reader.Get(),width,height);
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
            if (testing || stop.load()) break;
            throw Failure{"Stream ended",MF_E_END_OF_STREAM};
        }
        if (!sample) { Sleep(1); continue; }
        ComPtr<IMFMediaBuffer> buffer;
        check("Sample buffer",sample->ConvertToContiguousBuffer(&buffer));
        const DWORD needed=fmt.w*fmt.h*3/2;
        ComPtr<IMF2DBuffer> surface;
        if (SUCCEEDED(buffer.As(&surface))) {
            DWORD n=0;
            check("NV12 surface size",surface->GetContiguousLength(&n));
            if (n<needed || n>16*1024*1024) throw Failure{"Surface bounds",E_INVALIDARG};
            packed.resize(n);
            check("NV12 surface copy",surface->ContiguousCopyTo(packed.data(),n));
            UINT32 rows=fmt.h;
            if (fmt.h==1080 && n==fmt.w*1088*3/2) rows=1088;
            else if (n!=needed) throw Failure{"Unknown surface layout",E_INVALIDARG};
            convert(packed.data(),fmt.w,rows,width,height,back);
        } else {
            BYTE* p=nullptr;
            DWORD n=0;
            back.resize(static_cast<size_t>(width)*height);
            check("NV12 lock",buffer->Lock(&p,nullptr,&n));
            const UINT32 pitch=(n==needed ? fmt.w : fmt.pitch);
            UINT32 rows=fmt.h;
            if (fmt.h==1080 && n==pitch*1088*3/2) rows=1088;
            if (!p || n<pitch*rows*3/2) {
                buffer->Unlock();
                throw Failure{"NV12 buffer bounds",E_INVALIDARG};
            }
            convert(p,pitch,rows,width,height,back);
            buffer->Unlock();
        }
        if (testing) {
            auto a=back[width/4], b=back[3*width/4];
            if ((a>>16)<200 || (a&255)>45 || (b&255)<200 || (b>>16)>45)
                throw Failure{"Test colours",E_FAIL};
        } else {
            {
                std::lock_guard<std::mutex> guard(pixelsLock);
                pictureWidth=width; pictureHeight=height;
                front.swap(back);
            }
            lastFrame=GetTickCount64();
            decoded=count+1;
            PostMessageW(windowHandle,refresh,0,0);
        }
        ++count;
        if (count==1 || count%150==0)
            logLine("Decoded=%lu ticks=%lu elapsed_ms=%llu",count,ticks,GetTickCount64()-then);
    }
    logLine("End decoded=%lu ticks=%lu",count,ticks);
    if (testing && count!=12) throw Failure{"Test frame count",E_FAIL};
}

static std::thread capture;
static HWND fullButton, hdButton;
static bool started=false, ended=false, closing=false;
static ULONGLONG closeAt=0, rateAt=0;
static unsigned long rateCount=0;
static std::wstring message=L"GoPro HERO4";
static std::wstring hint=L"USB anschließen und 25 Sekunden warten. Dann Auflösung wählen.";

static int run(UINT32 width,UINT32 height) {
    HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    HRESULT mf=SUCCEEDED(com) ? MFStartup(MF_VERSION) : com;
    int result=0;
    try {
        check("MFStartup",mf);
        if (testing) {
            if (!h4::selftest()) throw Failure{"Device selection",E_FAIL};
            decode(1920,1080);
            decode(1280,720);
            logLine("PASS 24 decoded test frames, red and blue pixels verified");
        } else decode(width,height);
    } catch (const Failure& f) {
        logLine("Error %s 0x%08lX",f.stage,static_cast<unsigned long>(f.code));
        result=(std::string(f.stage)=="MI_02") ? 2 : 1;
    } catch (...) {
        logLine("Unexpected error");
        result=1;
    }
    if (SUCCEEDED(mf)) MFShutdown();
    if (SUCCEEDED(com)) CoUninitialize();
    if (!testing) PostMessageW(windowHandle,finished,static_cast<WPARAM>(result),0);
    return result;
}

static void start(UINT32 width,UINT32 height) {
    if (started || closing) return;
    started=true;
    ShowWindow(fullButton,SW_HIDE);
    ShowWindow(hdButton,SW_HIDE);
    SetFocus(windowHandle);
    message=L"GoPro wird geöffnet …";
    hint=L"Das erste Bild kann einige Sekunden dauern. Esc beendet die Vorschau.";
    InvalidateRect(windowHandle,nullptr,FALSE);
    rateAt=GetTickCount64();
    lastFrame=rateAt;
    capture=std::thread(run,width,height);
}

static void caption(HDC dc,RECT area,const std::wstring& text,int size,COLORREF color,int weight) {
    HFONT font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HGDIOBJ original=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    DrawTextW(dc,text.c_str(),-1,&area,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    SelectObject(dc,original);
    DeleteObject(font);
}

static void paint(HWND hwnd) {
    PAINTSTRUCT ps{};
    HDC dc=BeginPaint(hwnd,&ps);
    RECT rc{};
    GetClientRect(hwnd,&rc);
    const int w=rc.right,h=rc.bottom;
    auto clear=[&](RECT r,COLORREF color) {
        SetDCBrushColor(dc,color);
        FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    };
    if (started && !ended && decoded.load() && !closing) {
        int dw=std::min(w,h*16/9), dh=dw*9/16;
        int left=(w-dw)/2,top=(h-dh)/2;
        clear({0,0,w,top},0);
        clear({0,top+dh,w,h},0);
        clear({0,top,left,top+dh},0);
        clear({left+dw,top,w,top+dh},0);
        std::lock_guard<std::mutex> guard(pixelsLock);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=static_cast<LONG>(pictureWidth);
        bi.bmiHeader.biHeight=-static_cast<LONG>(pictureHeight);
        bi.bmiHeader.biPlanes=1;
        bi.bmiHeader.biBitCount=32;
        bi.bmiHeader.biCompression=BI_RGB;
        StretchDIBits(dc,left,top,dw,dh,0,0,bi.bmiHeader.biWidth,-bi.bmiHeader.biHeight,
                      front.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
    } else {
        clear(rc,RGB(14,22,32));
        const int cy=h/2;
        caption(dc,{0,cy-115,w,cy-87},L"HERO4    /    USB-VIDEO    •    v0.5",14,RGB(65,207,207),FW_SEMIBOLD);
        caption(dc,{0,cy-76,w,cy-18},message,32,RGB(249,250,252),FW_SEMIBOLD);
        caption(dc,{0,cy-14,w,cy+25},hint,16,RGB(191,205,220),FW_NORMAL);
        if (!started)
            caption(dc,{0,cy+104,w,cy+136},L"Lokale Vorschau ohne Aufnahme und ohne Ton",14,RGB(156,180,197),FW_NORMAL);
    }
    EndPaint(hwnd,&ps);
}

static LRESULT CALLBACK handle(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        auto button=[&](int id,const wchar_t* label) {
            HWND b=CreateWindowW(L"BUTTON",label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON,
                0,0,188,42,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                GetModuleHandleW(nullptr),nullptr);
            SendMessageW(b,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
            return b;
        };
        fullButton=button(101,L"1080p  starten");
        hdButton=button(102,L"720p  starten");
        SetTimer(hwnd,1,500,nullptr);
        return 0;
    }
    case WM_SIZE: {
        int x=LOWORD(lp)/2,y=HIWORD(lp)/2+45;
        MoveWindow(fullButton,x-196,y,188,42,TRUE);
        MoveWindow(hdButton,x+8,y,188,42,TRUE);
        InvalidateRect(hwnd,nullptr,FALSE);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto info=reinterpret_cast<MINMAXINFO*>(lp);
        info->ptMinTrackSize={620,380};
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp)==101) start(1920,1080);
        if (LOWORD(wp)==102) start(1280,720);
        return 0;
    case WM_KEYDOWN:
        if (wp==VK_ESCAPE) SendMessageW(hwnd,WM_CLOSE,0,0);
        else if (wp==VK_RETURN) start(1920,1080);
        return 0;
    case refresh:
        InvalidateRect(hwnd,nullptr,FALSE);
        return 0;
    case finished:
        ended=true;
        if (closing) { DestroyWindow(hwnd); return 0; }
        message=wp==2 ? L"Keine eindeutige GoPro gefunden" : L"Vorschau beendet";
        hint=wp==2 ? L"Genau eine HERO4 anschließen und das Programm neu starten." :
            L"Bitte den Bericht HERO4-Live-…txt prüfen und das Fenster schließen.";
        SetWindowTextW(hwnd,L"HERO4 Live  |  v0.5");
        InvalidateRect(hwnd,nullptr,FALSE);
        return 0;
    case WM_PAINT: paint(hwnd); return 0;
    case WM_TIMER: {
        ULONGLONG now=GetTickCount64();
        if (closing) {
            // A synchronous ReadSample may block forever after unplugging.
            if (now-closeAt>5000) TerminateProcess(GetCurrentProcess(),3);
        } else if (started && !ended && now-rateAt>=1000) {
            unsigned long n=decoded.load();
            wchar_t title[140];
            const ULONGLONG last=lastFrame.load();
            if (now>last && now-last>5000) {
                SetWindowTextW(hwnd,L"HERO4 Live  |  Warte auf Videodaten …  |  Esc beendet");
            } else if (n>0) {
                std::lock_guard<std::mutex> guard(pixelsLock);
                swprintf_s(title,L"HERO4 Live  |  %u × %u  |  %.1f Bilder/s  |  Esc beendet",
                    pictureWidth,pictureHeight,1000.0*(n-rateCount)/static_cast<double>(now-rateAt));
                SetWindowTextW(hwnd,title);
            }
            rateAt=now; rateCount=n;
        }
        return 0;
    }
    case WM_CLOSE:
        if (!started || ended) { DestroyWindow(hwnd); return 0; }
        if (!closing) {
            closing=true;
            closeAt=GetTickCount64();
            stop=true;
            message=L"Kamera wird freigegeben …";
            hint=L"Das Fenster schließt sich automatisch.";
            InvalidateRect(hwnd,nullptr,FALSE);
        }
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int show) {
    wchar_t exe[32768];
    DWORD size=GetModuleFileNameW(nullptr,exe,32768);
    if (!size || size>=32768) return 1;
    folder.assign(exe,size);
    folder.resize(folder.find_last_of(L"\\/")+1);
    testing=!wcscmp(args,L"--selftest");
    if (testing) {
        if (_wfopen_s(&report,(folder+L"decoder-test.txt").c_str(),L"w")!=0) return 1;
        int result=run(0,0);
        fclose(report);
        return result;
    }
    if (*args) return 1;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t file[100];
    swprintf_s(file,L"HERO4-Live-%04u%02u%02u-%02u%02u%02u.txt",
               now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond);
    if (_wfopen_s(&report,(folder+file).c_str(),L"wx")!=0) {
        MessageBoxW(nullptr,L"ZIP in einen beschreibbaren Ordner entpacken und erneut starten.",
                    L"HERO4 Live",MB_ICONWARNING);
        return 1;
    }
    logLine("HERO4 Live v0.5 | Windows Media Foundation | H264 -> NV12");
    WNDCLASSW cls{};
    cls.hInstance=instance;
    cls.lpszClassName=L"H4LivePreview";
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.lpfnWndProc=handle;
    if (!RegisterClassW(&cls)) return 1;
    windowHandle=CreateWindowW(cls.lpszClassName,L"HERO4 Live  |  v0.5",
        WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,980,590,
        nullptr,nullptr,instance,nullptr);
    if (!windowHandle) return 1;
    ShowWindow(windowHandle,show);
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (capture.joinable()) capture.join();
    fclose(report);
    return 0;
}
