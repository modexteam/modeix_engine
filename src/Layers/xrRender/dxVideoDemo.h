#pragma once

#if defined(DEBUG) && !defined(_EDITOR)
#include "../../xrEngine/VideoDemo.h"
#include "../../xrEngine/IGame_Level.h"
#include <array>
#include <cstring>
#include <vector>
#include <wrl/client.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <thread>

namespace
{
class VideoDemoCapture
{
    using Clock = std::chrono::steady_clock;
    static constexpr size_t capacity = 4;
#ifdef USE_DX11
    using Texture = Microsoft::WRL::ComPtr<ID3D11Texture2D>;
    std::array<Texture, capacity> staging;
#else
    Microsoft::WRL::ComPtr<IDirect3DSurface9> renderCopy;
    Microsoft::WRL::ComPtr<IDirect3DSurface9> systemCopy;
#endif
    std::array<std::vector<char>, capacity> pixels;
    size_t gpuRead = 0, gpuWrite = 0;
    size_t queueRead = 0, queueWrite = 0;
    std::mutex mutex;
    std::condition_variable ready;
    std::thread encoder;
    std::atomic<bool> failed{false};
    std::atomic<bool> done{false};
    bool stopping = false;
    bool keyDown[3]{};
    bool attempt = false;
    UINT width = 0, height = 0;
    Clock::duration period{};
    Clock::time_point next{};

    static HRESULT VideoType(IMFMediaType* type, REFGUID format, UINT w, UINT h, UINT fps)
    {
        HRESULT hr = type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
        if (SUCCEEDED(hr)) hr = type->SetGUID(MF_MT_SUBTYPE, format);
        if (SUCCEEDED(hr)) hr = MFSetAttributeSize(type, MF_MT_FRAME_SIZE, w, h);
        if (SUCCEEDED(hr)) hr = MFSetAttributeRatio(type, MF_MT_FRAME_RATE, fps, 1);
        if (SUCCEEDED(hr)) hr = MFSetAttributeRatio(type, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        if (SUCCEEDED(hr)) hr = type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        return hr;
    }

    HRESULT WriteVideo(const std::wstring& path, UINT fps, UINT bitrate, bool bgra, UINT divisor, bool hardware)
    {
        using Microsoft::WRL::ComPtr;
        const UINT w = (width / divisor) & ~1u;
        const UINT h = (height / divisor) & ~1u;
        if (!w || !h) return E_INVALIDARG;
        ComPtr<IMFSinkWriter> writer;
        ComPtr<IMFAttributes> attrs;
        ComPtr<IMFMediaType> output, input;
        HRESULT hr = MFCreateAttributes(attrs.GetAddressOf(), 2);
        if (SUCCEEDED(hr)) hr = attrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, hardware);
        if (SUCCEEDED(hr)) hr = attrs->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE);
        if (SUCCEEDED(hr)) hr = MFCreateSinkWriterFromURL(path.c_str(), nullptr, attrs.Get(), writer.GetAddressOf());
        if (SUCCEEDED(hr)) hr = MFCreateMediaType(output.GetAddressOf());
        if (SUCCEEDED(hr)) hr = VideoType(output.Get(), MFVideoFormat_H264, w, h, fps);
        if (SUCCEEDED(hr)) hr = output->SetUINT32(MF_MT_AVG_BITRATE, bitrate);
        DWORD stream = 0;
        if (SUCCEEDED(hr)) hr = writer->AddStream(output.Get(), &stream);
        if (SUCCEEDED(hr)) hr = MFCreateMediaType(input.GetAddressOf());
        if (SUCCEEDED(hr)) hr = VideoType(input.Get(), MFVideoFormat_NV12, w, h, fps);
        if (SUCCEEDED(hr)) hr = writer->SetInputMediaType(stream, input.Get(), nullptr);
        if (SUCCEEDED(hr)) hr = writer->BeginWriting();
        if (FAILED(hr)) return hr;

        const DWORD bytes = w * h * 3 / 2;
        LONGLONG frameIndex = 0;
        for (;;)
        {
            std::unique_lock lock(mutex);
            ready.wait(lock, [&] { return stopping || queueWrite != queueRead; });
            if (queueWrite == queueRead) break;
            const auto* rgb = reinterpret_cast<const BYTE*>(pixels[queueRead % capacity].data());
            lock.unlock();
            ComPtr<IMFMediaBuffer> buffer;
            ComPtr<IMFSample> sample;
            BYTE* nv12 = nullptr;
            hr = MFCreateMemoryBuffer(bytes, buffer.GetAddressOf());
            if (SUCCEEDED(hr)) hr = buffer->Lock(&nv12, nullptr, nullptr);
            if (FAILED(hr)) break;
            auto* chroma = nv12 + w * h;
            for (UINT y = 0; y < h; y += 2)
                for (UINT x = 0; x < w; x += 2)
                {
                    int red = 0, green = 0, blue = 0;
                    for (UINT dy = 0; dy < 2; ++dy)
                        for (UINT dx = 0; dx < 2; ++dx)
                        {
                            const auto* p = rgb + (size_t(y + dy) * width + x + dx) * divisor * 4;
                            const int r = p[bgra ? 2 : 0], g = p[1], b = p[bgra ? 0 : 2];
                            nv12[(y + dy) * w + x + dx] = BYTE(((66*r + 129*g + 25*b + 128) >> 8) + 16);
                            red += r; green += g; blue += b;
                        }
                    chroma[y / 2 * w + x] = BYTE(((-38*red - 74*green + 112*blue + 512) >> 10) + 128);
                    chroma[y / 2 * w + x + 1] = BYTE(((112*red - 94*green - 18*blue + 512) >> 10) + 128);
                }
            buffer->Unlock();
            hr = buffer->SetCurrentLength(bytes);
            if (SUCCEEDED(hr)) hr = MFCreateSample(sample.GetAddressOf());
            if (SUCCEEDED(hr)) hr = sample->AddBuffer(buffer.Get());
            const auto time = frameIndex * 10000000 / fps;
            const auto duration = (++frameIndex * 10000000 / fps) - time;
            if (SUCCEEDED(hr)) hr = sample->SetSampleTime(time);
            if (SUCCEEDED(hr)) hr = sample->SetSampleDuration(duration);
            if (SUCCEEDED(hr)) hr = writer->WriteSample(stream, sample.Get());
            if (FAILED(hr)) break;
            lock.lock();
            ++queueRead;
        }
        const HRESULT finalized = writer->Finalize();
        return FAILED(hr) ? hr : finalized;
    }

    void Encode(const std::wstring& path, UINT fps, UINT bitrate, bool bgra, UINT divisor, bool hardware)
    {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        HRESULT hr = com;
        if (SUCCEEDED(com))
        {
            hr = MFStartup(MF_VERSION, MFSTARTUP_FULL);
            if (SUCCEEDED(hr))
            {
                hr = WriteVideo(path, fps, bitrate, bgra, divisor, hardware);
                MFShutdown();
            }
            CoUninitialize();
        }
        failed = FAILED(hr);
        if (failed) Msg("! Video Demo: Media Foundation encoder error 0x%08X", unsigned(hr));
        done = true;
    }

    void ReleaseCaptureSurfaces()
    {
#ifdef USE_DX11
        for (auto& texture : staging) texture.Reset();
#else
        renderCopy.Reset();
        systemCopy.Reset();
#endif
    }

    bool StartEncoder(UINT w, UINT h, bool bgra, bool gpuScaled)
    {
        width = w;
        height = h;
        for (auto& frame : pixels)
            frame.resize(size_t(width) * height * 4);

        string_path outputRoot;
        FS.update_path(outputRoot, "$app_data_root$", "videodemo");
        std::error_code ec;
        const auto root = std::filesystem::absolute(std::filesystem::path(outputRoot), ec);
        if (ec)
            return false;
        std::filesystem::create_directories(root, ec);
        if (ec)
            return false;
        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
        const auto path = root / (L"gameplay-" + std::to_wstring(stamp) + L".mp4");
        const UINT fps = g_videoDemo.fps;
        const UINT bitrate = g_videoDemo.bitrateMbps * 1000000u;
        const UINT divisor = !gpuScaled && g_videoDemo.scale ? 2 : 1;
        const bool hardware = g_videoDemo.hardware;
        stopping = false;
        failed = done = false;
        gpuRead = gpuWrite = queueRead = queueWrite = 0;
        next = Clock::now();
        period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1. / fps));
        g_videoDemo.frames = g_videoDemo.dropped = 0;
        encoder = std::thread([this, path = path.wstring(), fps, bitrate, bgra, divisor, hardware] {
            Encode(path, fps, bitrate, bgra, divisor, hardware);
        });
        return true;
    }

public:
    ~VideoDemoCapture() { Reset(); }

    void Reset()
    {
        g_videoDemo.recording = g_videoDemo.paused = false;
        Finish();
        if (encoder.joinable())
            Reap();
        attempt = false;
    }

    void Finish()
    {
        if (!encoder.joinable()) return;
        {
            std::lock_guard lock(mutex);
            stopping = true;
        }
        ready.notify_one();
    }

    void Reap()
    {
        encoder.join();
        ReleaseCaptureSurfaces();
        for (auto& frame : pixels) std::vector<char>().swap(frame);
        g_videoDemo.status = failed ? "Media Foundation H.264 failed; see engine log (Windows N: install Media Feature Pack)" : "Saved in appdata/videodemo";
    }

    void Controls()
    {
        g_videoDemo.supported = true;
        const auto* keys = SDL_GetKeyboardState(nullptr);
        const int bindings[] = {g_videoDemo.recordKey, g_videoDemo.pauseKey, g_videoDemo.stopKey};
        for (int i = 0; i < 3; ++i)
        {
            const bool pressed = bindings[i] < 4 && keys[SDL_SCANCODE_F9 + bindings[i]];
            if (g_pGameLevel && pressed && !keyDown[i])
            {
                if (i == 0) { g_videoDemo.recording = !g_videoDemo.recording; g_videoDemo.paused = false; }
                if (i == 1 && g_videoDemo.recording) g_videoDemo.paused = !g_videoDemo.paused;
                if (i == 2) { g_videoDemo.recording = false; g_videoDemo.paused = false; }
            }
            keyDown[i] = pressed;
        }
        if (done && encoder.joinable())
        {
            g_videoDemo.recording = false;
            Reap();
        }
        if (!g_videoDemo.recording || !g_pGameLevel)
        {
            g_videoDemo.recording = false;
            Finish();
            attempt = false;
        }
    }

#ifdef USE_DX11
    bool Start(ID3D11Device* device, D3D11_TEXTURE2D_DESC desc)
    {
        if (desc.SampleDesc.Count != 1 || desc.Width == 0 || desc.Height == 0 || desc.Width > 8192 || desc.Height > 8192)
            return false;
        const bool bgra = desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM || desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        if (!bgra && desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM && desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
            return false;
        width = desc.Width;
        height = desc.Height;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.BindFlags = desc.MiscFlags = 0;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        for (auto& texture : staging)
            if (FAILED(device->CreateTexture2D(&desc, nullptr, texture.ReleaseAndGetAddressOf())))
                return false;
        return StartEncoder(desc.Width, desc.Height, bgra, false);
    }

    void Frame(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target)
    {
        if (!target || !g_videoDemo.recording || (stopping && encoder.joinable())) return;
        if (!attempt)
        {
            attempt = true;
            g_videoDemo.status = "Could not start video capture";
            Microsoft::WRL::ComPtr<ID3D11Resource> resource;
            target->GetResource(resource.GetAddressOf());
            Texture source;
            D3D11_TEXTURE2D_DESC info{};
            if (resource && SUCCEEDED(resource.As(&source))) source->GetDesc(&info);
            if (!info.Width || !Start(device, info))
            {
                g_videoDemo.recording = false;
                for (auto& texture : staging) texture.Reset();
                for (auto& frame : pixels) std::vector<char>().swap(frame);
                return;
            }
            g_videoDemo.status = "Recording";
        }
        if (gpuRead != gpuWrite)
        {
            auto* texture = staging[gpuRead % capacity].Get();
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(context->Map(texture, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped)))
            {
                std::unique_lock lock(mutex, std::try_to_lock);
                if (lock && queueWrite - queueRead < capacity)
                {
                    auto& frame = pixels[queueWrite++ % capacity];
                    const size_t pitch = size_t(width) * 4;
                    for (UINT y = 0; y < height; ++y)
                        std::memcpy(frame.data() + y * pitch, static_cast<const char*>(mapped.pData) + y * mapped.RowPitch, pitch);
                    ++g_videoDemo.frames;
                    lock.unlock();
                    ready.notify_one();
                }
                else ++g_videoDemo.dropped;
                context->Unmap(texture, 0);
                ++gpuRead;
            }
        }
        const auto now = Clock::now();
        if (g_videoDemo.paused) { next = now; return; }
        if (now < next) return;
        next += period;
        if (next < now) next = now + period;
        if (gpuWrite - gpuRead >= capacity) { ++g_videoDemo.dropped; return; }
        Microsoft::WRL::ComPtr<ID3D11Resource> source;
        target->GetResource(source.GetAddressOf());
        if (source) context->CopyResource(staging[gpuWrite++ % capacity].Get(), source.Get());
    }
#else
    // D3D9 cannot map an asynchronously copied render target. Downscale on the
    // GPU before the synchronous readback, only on frames due for capture.
    void Frame(IDirect3DDevice9* device, IDirect3DSurface9* target)
    {
        if (!target || !g_videoDemo.recording || (stopping && encoder.joinable())) return;
        if (!attempt)
        {
            attempt = true;
            g_videoDemo.status = "Could not start D3D9 video capture";
            D3DSURFACE_DESC desc{};
            if (FAILED(target->GetDesc(&desc)) || desc.Width < 4 || desc.Height < 4 ||
                (desc.Format != D3DFMT_X8R8G8B8 && desc.Format != D3DFMT_A8R8G8B8))
            {
                g_videoDemo.recording = false;
                return;
            }
            const UINT divisor = g_videoDemo.scale ? 2 : 1;
            const UINT w = (desc.Width / divisor) & ~1u;
            const UINT h = (desc.Height / divisor) & ~1u;
            if (FAILED(device->CreateRenderTarget(w, h, desc.Format, D3DMULTISAMPLE_NONE, 0, FALSE,
                    renderCopy.ReleaseAndGetAddressOf(), nullptr)) ||
                FAILED(device->CreateOffscreenPlainSurface(w, h, desc.Format, D3DPOOL_SYSTEMMEM,
                    systemCopy.ReleaseAndGetAddressOf(), nullptr)) ||
                !StartEncoder(w, h, true, true))
            {
                g_videoDemo.recording = false;
                ReleaseCaptureSurfaces();
                for (auto& frame : pixels) std::vector<char>().swap(frame);
                return;
            }
            g_videoDemo.status = "Recording (D3D9)";
        }
        const auto now = Clock::now();
        if (g_videoDemo.paused) { next = now; return; }
        if (now < next) return;
        next += period;
        if (next < now) next = now + period;
        {
            std::unique_lock lock(mutex, std::try_to_lock);
            if (!lock || queueWrite - queueRead >= capacity)
            {
                ++g_videoDemo.dropped;
                return;
            }
        }
        D3DLOCKED_RECT mapped{};
        if (FAILED(device->StretchRect(target, nullptr, renderCopy.Get(), nullptr, D3DTEXF_LINEAR)) ||
            FAILED(device->GetRenderTargetData(renderCopy.Get(), systemCopy.Get())) ||
            FAILED(systemCopy->LockRect(&mapped, nullptr, D3DLOCK_READONLY)))
        {
            ++g_videoDemo.dropped;
            return;
        }
        {
            std::lock_guard lock(mutex);
            auto& frame = pixels[queueWrite++ % capacity];
            const size_t pitch = size_t(width) * 4;
            for (UINT y = 0; y < height; ++y)
                std::memcpy(frame.data() + y * pitch, static_cast<const char*>(mapped.pBits) + y * mapped.Pitch, pitch);
            ++g_videoDemo.frames;
        }
        systemCopy->UnlockRect();
        ready.notify_one();
    }
#endif
};

VideoDemoCapture videoDemoCapture;
}
#endif
