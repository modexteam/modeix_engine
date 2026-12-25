#pragma once

#if defined(DEBUG) && !defined(_EDITOR)
#include "../../xrEngine/VideoDemo.h"
#include "../../xrEngine/IGame_Level.h"
#include <array>
#include <cstring>
#include <vector>
#include <wrl/client.h>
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
    HANDLE process = nullptr;
    bool stopping = false;
    bool keyDown[3]{};
    bool attempt = false;
    UINT width = 0, height = 0;
    Clock::duration period{};
    Clock::time_point next{};

    void Encode(HANDLE pipe, HANDLE child)
    {
        for (;;)
        {
            std::unique_lock lock(mutex);
            ready.wait(lock, [&] { return stopping || queueWrite != queueRead; });
            if (queueWrite == queueRead)
                break;
            const auto& frame = pixels[queueRead % capacity];
            lock.unlock();
            DWORD written = 0;
            if (!WriteFile(pipe, frame.data(), DWORD(frame.size()), &written, nullptr) || written != frame.size())
            {
                failed = true;
                break;
            }
            lock.lock();
            ++queueRead;
        }
        CloseHandle(pipe);
        if (WaitForSingleObject(child, 15000) == WAIT_TIMEOUT)
        {
            TerminateProcess(child, 1);
            failed = true;
        }
        DWORD code = 1;
        GetExitCodeProcess(child, &code);
        if (code != 0)
            failed = true;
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
        wchar_t executable[MAX_PATH]{};
        const DWORD length = SearchPathW(nullptr, L"ffmpeg.exe", nullptr, MAX_PATH, executable, nullptr);
        if (!length || length >= MAX_PATH)
        {
            g_videoDemo.status = "ffmpeg.exe not found in PATH";
            return false;
        }
        SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        HANDLE read = nullptr, write = nullptr;
        if (!CreatePipe(&read, &write, &security, 0))
            return false;
        HANDLE sink = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, 0, nullptr);
        if (sink == INVALID_HANDLE_VALUE || !SetHandleInformation(write, HANDLE_FLAG_INHERIT, 0))
        {
            if (sink != INVALID_HANDLE_VALUE) CloseHandle(sink);
            CloseHandle(read);
            CloseHandle(write);
            return false;
        }
        STARTUPINFOW start{};
        start.cb = sizeof(start);
        start.dwFlags = STARTF_USESTDHANDLES;
        start.hStdInput = read;
        start.hStdOutput = start.hStdError = sink;
        PROCESS_INFORMATION child{};
        const int fps = g_videoDemo.fps;
        const auto quality = std::to_wstring(g_videoDemo.quality);
        const int scale = gpuScaled ? 0 : g_videoDemo.scale;
        std::wstring cmd = L"\"ffmpeg.exe\" -hide_banner -loglevel error -n -f rawvideo -pixel_format ";
        cmd += bgra ? L"bgra" : L"rgba";
        cmd += L" -video_size " + std::to_wstring(width) + L"x" + std::to_wstring(height) +
            L" -framerate " + std::to_wstring(fps) + L" -i pipe:0 -an ";
        cmd += scale == 1 ? L"-vf scale=trunc(iw/4)*2:trunc(ih/4)*2 " : L"-vf scale=trunc(iw/2)*2:trunc(ih/2)*2 ";
        switch (g_videoDemo.encoder)
        {
        case 1: cmd += L"-c:v h264_nvenc -preset p2 -cq " + quality; break;
        case 2: cmd += L"-c:v h264_qsv -preset veryfast -global_quality " + quality; break;
        case 3: cmd += L"-c:v h264_amf -quality speed -rc cqp -qp_i " + quality + L" -qp_p " + quality; break;
        default: cmd += L"-c:v libx264 -preset ultrafast -threads 2 -crf " + quality; break;
        }
        cmd += L" -pix_fmt yuv420p \"" + path.wstring() + L"\"";
        const BOOL launched = CreateProcessW(executable, cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &start, &child);
        CloseHandle(read);
        CloseHandle(sink);
        if (!launched)
        {
            CloseHandle(write);
            return false;
        }
        CloseHandle(child.hThread);
        process = child.hProcess;
        stopping = false;
        failed = done = false;
        gpuRead = gpuWrite = queueRead = queueWrite = 0;
        next = Clock::now();
        period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1. / fps));
        g_videoDemo.frames = g_videoDemo.dropped = 0;
        encoder = std::thread([this, write, handle = process] { Encode(write, handle); });
        return true;
    }

public:
    ~VideoDemoCapture() { Reset(); }

    void Reset()
    {
        g_videoDemo.recording = g_videoDemo.paused = false;
        Finish();
        if (encoder.joinable())
        {
            if (WaitForSingleObject(process, 5000) == WAIT_TIMEOUT)
                TerminateProcess(process, 1);
            Reap();
        }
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
        CloseHandle(process);
        process = nullptr;
        ReleaseCaptureSurfaces();
        for (auto& frame : pixels) std::vector<char>().swap(frame);
        g_videoDemo.status = failed ? "Encoder failed; check FFmpeg and selected codec" : "Saved in appdata/videodemo";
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
