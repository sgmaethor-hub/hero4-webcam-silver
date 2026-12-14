// SPDX-License-Identifier: GPL-2.0
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dshow.h>
#include <dvdmedia.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <wrl/client.h>
#include <atomic>
#include <cstdio>
#include <cstdarg>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "video.h"

using Microsoft::WRL::ComPtr;
static FILE* report = nullptr;

static void line(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char text[512];
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    puts(text);
    if (report) { fprintf(report, "%s\n", text); fflush(report); }
}

static bool check(const char* stage, HRESULT hr) {
    line("  %s  0x%08lX", stage, static_cast<unsigned long>(hr));
    return SUCCEEDED(hr);
}

static void totals(const h4::Stats& s) {
    line("  Samples=%llu Bytes=%llu AnnexB_SPS=%llu PPS=%llu IDR=%llu NonIDR=%llu",
         s.samples, s.bytes, s.sps, s.pps, s.idr, s.slices);
}

// Legacy DirectShow sample grabber interfaces, no qedit.h dependency.
struct __declspec(uuid("0579154A-2B53-4994-B0D0-E773148EFF85")) GrabCB : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SampleCB(double, IMediaSample*) = 0;
    virtual HRESULT STDMETHODCALLTYPE BufferCB(double, BYTE*, long) = 0;
};
struct __declspec(uuid("6B652FFF-11FE-4fce-92AD-0266B5D7C78F")) Grab : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SetOneShot(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetMediaType(const AM_MEDIA_TYPE*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetConnectedMediaType(AM_MEDIA_TYPE*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetBufferSamples(BOOL) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentBuffer(long*, long*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentSample(IMediaSample**) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetCallback(GrabCB*, long) = 0;
};
static const CLSID grabClass = {0xc1f400a0,0x3f08,0x11d3,{0x9f,0x0b,0x00,0x60,0x08,0x03,0x9e,0x37}};
static const CLSID nullClass = {0xc1f400a4,0x3f08,0x11d3,{0x9f,0x0b,0x00,0x60,0x08,0x03,0x9e,0x37}};

class Counter final : public GrabCB {
    std::atomic<ULONG> refs{1};
    std::mutex guard;
    h4::Stats data;
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (riid != IID_IUnknown && riid != __uuidof(GrabCB)) return E_NOINTERFACE;
        *out = static_cast<GrabCB*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG left = --refs;
        if (!left) delete this;
        return left;
    }
    HRESULT STDMETHODCALLTYPE SampleCB(double, IMediaSample* sample) override {
        BYTE* p = nullptr;
        if (!sample) return S_OK;
        long len = sample->GetActualDataLength();
        if (len > 0 && len <= sample->GetSize() && SUCCEEDED(sample->GetPointer(&p))) {
            std::lock_guard<std::mutex> lock(guard);
            data.add(p, static_cast<size_t>(len));
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE BufferCB(double, BYTE*, long) override { return E_NOTIMPL; }
    h4::Stats read() { std::lock_guard<std::mutex> lock(guard); return data; }
};

static ComPtr<IMoniker> findCamera() {
    ComPtr<ICreateDevEnum> dev;
    ComPtr<IEnumMoniker> it;
    ComPtr<IMoniker> result;
    if (!check("DS device enumerator", CoCreateInstance(CLSID_SystemDeviceEnum, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dev)))) return {};
    HRESULT hr = dev->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &it, 0);
    if (!check("DS enumerate video", hr) || hr != S_OK) return {};
    ComPtr<IMoniker> m;
    int count = 0;
    while (it->Next(1, m.ReleaseAndGetAddressOf(), nullptr) == S_OK) {
        ComPtr<IPropertyBag> bag;
        if (FAILED(m->BindToStorage(nullptr, nullptr, IID_PPV_ARGS(&bag)))) continue;
        VARIANT v;
        VariantInit(&v);
        if (SUCCEEDED(bag->Read(L"DevicePath", &v, nullptr)) &&
            v.vt == VT_BSTR && v.bstrVal && h4::matches(v.bstrVal)) {
            ++count;
            result = m;
        }
        VariantClear(&v);
    }
    line("  DS matching MI_02 devices=%d", count);
    if (count != 1) result.Reset();
    return result;
}

static ComPtr<IPin> pin(IBaseFilter* filter, PIN_DIRECTION direction) {
    ComPtr<IEnumPins> it;
    if (FAILED(filter->EnumPins(&it))) return {};
    ComPtr<IPin> p;
    while (it->Next(1, p.ReleaseAndGetAddressOf(), nullptr) == S_OK) {
        PIN_DIRECTION d;
        if (SUCCEEDED(p->QueryDirection(&d)) && d == direction) return p;
    }
    return {};
}

static void dispose(AM_MEDIA_TYPE* mt) {
    if (!mt) return;
    if (mt->pbFormat) CoTaskMemFree(mt->pbFormat);
    if (mt->pUnk) mt->pUnk->Release();
    CoTaskMemFree(mt);
}

static bool selectH264(IAMStreamConfig* config, int width, int height) {
    int count = 0, size = 0;
    if (!check("DS GetNumberOfCapabilities",config->GetNumberOfCapabilities(&count, &size)) ||
        size <= 0 || size > 65536 || count > 4096) return false;
    std::vector<BYTE> caps(size);
    for (int i = 0; i < count; ++i) {
        AM_MEDIA_TYPE* raw = nullptr;
        HRESULT hr = config->GetStreamCaps(i, &raw, caps.data());
        std::unique_ptr<AM_MEDIA_TYPE, decltype(&dispose)> mt(raw, &dispose);
        if (hr != S_OK || !mt || !mt->pbFormat || mt->majortype != MEDIATYPE_Video ||
            mt->subtype != MFVideoFormat_H264) continue;
        // The Windows sample grabber accepts VIDEOINFO, not VIDEOINFO2.
        if (mt->formattype != FORMAT_VideoInfo || mt->cbFormat < sizeof(VIDEOINFOHEADER)) continue;
        const auto* v = reinterpret_cast<const VIDEOINFOHEADER*>(mt->pbFormat);
        line("  DS H264 VIDEOINFO %ldx%ld interval=%lld", v->bmiHeader.biWidth,
             v->bmiHeader.biHeight, v->AvgTimePerFrame);
        if (v->bmiHeader.biWidth == width && v->bmiHeader.biHeight == height &&
            check("DS SetFormat",config->SetFormat(mt.get()))) return true;
    }
    line("  DS kein einstellbares H264 VIDEOINFO fuer diesen Modus");
    return false;
}

static bool directShow(int w, int h) {
    line("\nDirectShow H264 %dx%d (12 s)", w, h);
    auto m = findCamera();
    if (!m) return false;
    ComPtr<Counter> counter;
    counter.Attach(new Counter);
    ComPtr<IBaseFilter> source, grabber, sink;
    ComPtr<Grab> grab;
    ComPtr<IGraphBuilder> graph;
    if (!check("DS Bind", m->BindToObject(nullptr,nullptr,IID_PPV_ARGS(&source))) ||
        !check("DS graph",CoCreateInstance(CLSID_FilterGraph,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&graph))) ||
        !check("DS source",graph->AddFilter(source.Get(),L"HERO4"))) return false;
    auto output = pin(source.Get(),PINDIR_OUTPUT);
    ComPtr<IAMStreamConfig> config;
    if (!output) { line("  DS kein Ausgang"); return false; }
    if (!check("DS IAMStreamConfig",output.As(&config)) || !selectH264(config.Get(),w,h)) return false;
    if (!check("DS SampleGrabber",CoCreateInstance(grabClass,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&grabber))) ||
        !check("DS NullRenderer",CoCreateInstance(nullClass,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&sink))) ||
        !check("DS Grab interface",grabber.As(&grab)) ||
        !check("DS add grabber",graph->AddFilter(grabber.Get(),L"Count")) ||
        !check("DS add sink",graph->AddFilter(sink.Get(),L"Discard"))) return false;
    AM_MEDIA_TYPE request{};
    request.majortype = MEDIATYPE_Video;
    request.subtype = MFVideoFormat_H264;
    request.formattype = FORMAT_VideoInfo;
    if (!check("DS H264 type",grab->SetMediaType(&request))) return false;
    auto input = pin(grabber.Get(),PINDIR_INPUT);
    auto pass = pin(grabber.Get(),PINDIR_OUTPUT);
    auto discard = pin(sink.Get(),PINDIR_INPUT);
    if (!input || !pass || !discard) { line("  DS Pin fehlt"); return false; }
    if (!check("DS connect capture",graph->ConnectDirect(output.Get(),input.Get(),nullptr)) ||
        !check("DS connect sink",graph->ConnectDirect(pass.Get(),discard.Get(),nullptr))) return false;
    ComPtr<IMediaControl> control;
    if (!check("DS control",graph.As(&control)) ||
        !check("DS callback",grab->SetCallback(counter.Get(),0))) return false;
    if (check("DS Run",control->Run())) {
        Sleep(12000);
        OAFilterState state = State_Stopped;
        check("DS GetState",control->GetState(500,&state));
        line("  DS state=%ld (2=running)",static_cast<long>(state));
    }
    check("DS Stop",control->Stop());
    grab->SetCallback(nullptr,0);
    auto stats=counter->read();
    totals(stats);
    return stats.bytes != 0;
}

struct Devices {
    IMFActivate** list = nullptr;
    UINT32 count = 0;
    ~Devices() {
        for (UINT32 i=0; i<count; ++i) list[i]->Release();
        CoTaskMemFree(list);
    }
};

static bool readNative(IMFMediaSource* source) {
    ComPtr<IMFAttributes> attrs;
    ComPtr<IMFSourceReader> reader;
    if (!check("MF reader attributes",MFCreateAttributes(&attrs,1)) ||
        !check("MF no converters",attrs->SetUINT32(MF_READWRITE_DISABLE_CONVERTERS,TRUE)) ||
        !check("MF SourceReader",MFCreateSourceReaderFromMediaSource(source,attrs.Get(),&reader)))
        return false;
    const DWORD stream = static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
    ComPtr<IMFMediaType> selected;
    for (DWORD i=0;i<256;++i) {
        ComPtr<IMFMediaType> t;
        HRESULT hr = reader->GetNativeMediaType(stream,i,&t);
        if (hr == MF_E_NO_MORE_TYPES) break;
        if (FAILED(hr)) { check("MF GetNativeMediaType",hr); break; }
        GUID subtype{};
        UINT32 w=0,h=0,n=0,d=0;
        if (FAILED(t->GetGUID(MF_MT_SUBTYPE,&subtype))) continue;
        MFGetAttributeSize(t.Get(),MF_MT_FRAME_SIZE,&w,&h);
        MFGetAttributeRatio(t.Get(),MF_MT_FRAME_RATE,&n,&d);
        line("  MF native subtype=%08lX %ux%u fps=%u/%u",subtype.Data1,w,h,n,d);
        if (subtype == MFVideoFormat_H264 && (!selected || (w==1920 && h==1080))) selected=t;
    }
    if (!selected) { line("  MF kein nativer H264-Videotyp"); return false; }
    if (!check("MF SetCurrentMediaType",reader->SetCurrentMediaType(stream,nullptr,selected.Get())) ||
        !check("MF SetStreamSelection",reader->SetStreamSelection(stream,TRUE))) return false;
    line("  MF ReadSample (bis zu 60 Samples)");
    h4::Stats stats;
    auto start = GetTickCount64();
    while (GetTickCount64()-start<10000 && stats.samples<60) {
        DWORD flags=0;
        ComPtr<IMFSample> sample;
        HRESULT hr = reader->ReadSample(stream,0,nullptr,&flags,nullptr,&sample);
        if (FAILED(hr)) { check("MF ReadSample",hr); break; }
        if (flags) line("  MF flags=0x%08lX",flags);
        if (flags & (MF_SOURCE_READERF_ERROR|MF_SOURCE_READERF_ENDOFSTREAM)) break;
        if (!sample) { Sleep(10); continue; }
        ComPtr<IMFMediaBuffer> data;
        if (FAILED(sample->ConvertToContiguousBuffer(&data))) break;
        BYTE* p=nullptr;
        DWORD len=0;
        if (FAILED(data->Lock(&p,nullptr,&len))) break;
        stats.add(p,len);
        data->Unlock();
    }
    totals(stats);
    return stats.bytes != 0;
}

static bool mediaFoundation() {
    line("\nMedia Foundation H264");
    ComPtr<IMFAttributes> attrs;
    Devices dev;
    if (!check("MF attributes",MFCreateAttributes(&attrs,1)) ||
        !check("MF video input",attrs->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,
                                              MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID)) ||
        !check("MF enumerate",MFEnumDeviceSources(attrs.Get(),&dev.list,&dev.count))) return false;
    IMFActivate* match = nullptr;
    unsigned matches=0;
    for (UINT32 i=0;i<dev.count;i++) {
        WCHAR* path = nullptr;
        UINT32 length = 0;
        if (SUCCEEDED(dev.list[i]->GetAllocatedString(
            MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK,&path,&length))) {
            if (path && h4::matches(path)) { ++matches; match = dev.list[i]; }
            CoTaskMemFree(path);
        }
    }
    line("  MF matching MI_02 devices=%u",matches);
    if (matches!=1) return false;
    ComPtr<IMFMediaSource> source;
    if (!check("MF ActivateObject",match->ActivateObject(IID_PPV_ARGS(&source)))) return false;
    bool ok=readNative(source.Get());
    match->ShutdownObject();
    return ok;
}

// Cap each blocking driver test. No child processes, services or driver changes.
template<typename F> static bool bounded(F test) {
    HANDLE done = CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if (!done) return false;
    std::thread timer([done] {
        if (WaitForSingleObject(done,35000)==WAIT_TIMEOUT) {
            line("TIMEOUT nach 35 s. Test endet, bitte Bericht aufbewahren.");
            TerminateProcess(GetCurrentProcess(),3);
        }
    });
    bool result=test();
    SetEvent(done);
    timer.join();
    CloseHandle(done);
    return result;
}

// Use a real DirectShow allocator and a synthetic sample. No cameras needed.
static bool sampleTest(Counter* c) {
    ComPtr<IMemAllocator> allocator;
    if (!check("DS allocator", CoCreateInstance(CLSID_MemoryAllocator, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&allocator)))) return false;
    ALLOCATOR_PROPERTIES request{1,4096,1,0}, actual{};
    if (!check("DS buffer properties",allocator->SetProperties(&request,&actual)) ||
        !check("DS commit buffer",allocator->Commit())) return false;
    ComPtr<IMediaSample> sample;
    if (!check("DS buffer",allocator->GetBuffer(&sample,nullptr,nullptr,0))) return false;
    const BYTE data[] = {0,0,0,1,0x67,0x64,0,0,1,0x68,0x07,0,0,1,0x65,0x88};
    BYTE* p=nullptr;
    if (sample->GetSize()<static_cast<long>(sizeof data) ||
        FAILED(sample->GetPointer(&p)) || !p) return false;
    memcpy(p,data,sizeof data);
    if (FAILED(sample->SetActualDataLength(static_cast<long>(sizeof data))) ||
        FAILED(c->SampleCB(0,sample.Get()))) return false;
    sample.Reset();
    allocator->Decommit();
    auto stats=c->read();
    totals(stats);
    return stats.samples==1 && stats.bytes==sizeof data && stats.sps==1 &&
           stats.pps==1 && stats.idr==1 && stats.slices==0;
}

static bool components() {
    ComPtr<IBaseFilter> filter, sink;
    ComPtr<Grab> grab;
    bool ok=check("SampleGrabber",CoCreateInstance(grabClass,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&filter))) &&
        check("Grab interface",filter.As(&grab)) &&
        check("NullRenderer",CoCreateInstance(nullClass,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&sink)));
    if (ok) {
        ComPtr<Counter> c;
        c.Attach(new Counter);
        ok=check("Grab callback",grab->SetCallback(c.Get(),0)) && sampleTest(c.Get());
        grab->SetCallback(nullptr,0);
    }
    HRESULT hr=MFStartup(MF_VERSION);
    if (check("Media Foundation",hr)) MFShutdown();
    return ok && SUCCEEDED(hr);
}

int wmain(int argc, wchar_t** argv) {
    if (!h4::selftest()) return 1;
    if (argc==2 && !wcscmp(argv[1],L"--selftest")) {
        puts("OK: target matching, sample counter and Annex B markers");
        return 0;
    }
    if (FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))) return 1;
    if (argc==2 && !wcscmp(argv[1],L"--components")) {
        bool ok=components();
        CoUninitialize();
        return ok ? 0 : 1;
    }
    if (argc!=1) { CoUninitialize(); return 1; }
    puts("HERO4 Windows-Diagnose v0.4 | Nur das USB-Videogeraet 1D6B:0104 MI_02");
    puts("Kamera-App, Teams und OBS schliessen. Nur eine passende Kamera anschliessen.");
    puts("Der Test liest Video. Nur Messwerte werden gespeichert, kein Bild oder Ton.");
    puts("Zum Start Eingabetaste druecken. Zum Abbrechen Fenster schliessen.");
    if (getchar()!='\n') { CoUninitialize(); return 1; }
    wchar_t exe[32768];
    DWORD size=GetModuleFileNameW(nullptr,exe,32768);
    if (!size || size>=32768) { CoUninitialize(); return 1; }
    std::wstring dir(exe,size);
    dir.resize(dir.find_last_of(L"\\/")+1);
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t file[100];
    swprintf_s(file,L"HERO4-Test-%04u%02u%02u-%02u%02u%02u.txt",
               now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond);
    if (_wfopen_s(&report,(dir+file).c_str(),L"wx")!=0) {
        puts("Bericht nicht schreibbar. ZIP in eigenen Ordner entpacken. Eingabetaste zum Beenden.");
        getchar(); CoUninitialize(); return 1;
    }
    line("HERO4 Windows-Diagnose v0.4 | 1D6B:0104 MI_02");
    bool full=bounded([] {return directShow(1920,1080);});
    Sleep(3000);
    bool hd=bounded([] {return directShow(1280,720);});
    Sleep(3000);
    bool mf=bounded([] {
        if (!check("MFStartup",MFStartup(MF_VERSION))) return false;
        bool ok=mediaFoundation();
        MFShutdown();
        return ok;
    });
    line("\nDaten empfangen (1=ja, 0=nein): DS1080=%d DS720=%d MF=%d",full,hd,mf);
    line("Keine Dekodierung. Ein Datenempfang ist noch kein Bildnachweis.");
    fclose(report);
    report=nullptr;
    CoUninitialize();
    puts("Fertig. HERO4-Test-...txt liegt neben der EXE. Eingabetaste zum Beenden.");
    getchar();
    return 0;
}
