#pragma once

#ifdef _WIN32
#include "R5Acceleration.h"
#include "R5RasterPipeline.h"
#include "R5LevelGeometry.h"
#include "R5UploadBatch.h"
#include <array>

namespace R5
{
using Microsoft::WRL::ComPtr;

// Experimental presentation backend. Owns its HWND and GPU resources so
// existing DX9/11 renderers keep exclusive ownership of the main game window.
class Preview final : public pureFrame, public pureAppEnd
{
    static constexpr UINT Buffers = 2;
    inline static Preview* activePreview = nullptr;
    DXGI_ADAPTER_DESC1 adapterDesc{};
    ComPtr<IDXGIAdapter3> memoryAdapter;

    void LogMemory() const
    {
        if (!memoryAdapter) return;
        for (const auto group : {DXGI_MEMORY_SEGMENT_GROUP_LOCAL, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL})
        {
            DXGI_QUERY_VIDEO_MEMORY_INFO info{};
            if (SUCCEEDED(memoryAdapter->QueryVideoMemoryInfo(0, group, &info)))
                Msg("* R5 GPU memory (%s, process): %llu / %llu MiB", group == DXGI_MEMORY_SEGMENT_GROUP_LOCAL ? "local" : "non-local",
                    static_cast<unsigned long long>(info.CurrentUsage >> 20), static_cast<unsigned long long>(info.Budget >> 20));
        }
    }

    void LogAdapter() const
    {
        char name[512]{};
        WideCharToMultiByte(CP_UTF8, 0, adapterDesc.Description, -1, name, sizeof(name), nullptr, nullptr);
        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1,
            D3D_FEATURE_LEVEL_12_0, D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
        D3D12_FEATURE_DATA_FEATURE_LEVELS feature{UINT(std::size(levels)), levels, D3D_FEATURE_LEVEL_11_0};
        const HRESULT fl = device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &feature, sizeof(feature));
        D3D12_FEATURE_DATA_D3D12_OPTIONS5 options{};
        const HRESULT dxr = device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options, sizeof(options));
        Msg("* R5 GPU: %s [%04X:%04X], LUID %08X:%08X", name, adapterDesc.VendorId, adapterDesc.DeviceId,
            unsigned(adapterDesc.AdapterLuid.HighPart), unsigned(adapterDesc.AdapterLuid.LowPart));
        if (SUCCEEDED(fl))
            Msg("* R5 GPU: feature level %u_%u", unsigned(feature.MaxSupportedFeatureLevel) >> 12,
                (unsigned(feature.MaxSupportedFeatureLevel) >> 8) & 0xf);
        else Msg("! R5 GPU: feature-level query failed (0x%08X); device creation required 11_0", unsigned(fl));
        if (FAILED(dxr)) Msg("! R5 GPU: DXR Options5 unavailable (0x%08X)", unsigned(dxr));
        else if (!options.RaytracingTier) Msg("* R5 GPU: no DXR support reported; raster remains available");
        else Msg("* R5 GPU: DXR tier %u.%u", unsigned(options.RaytracingTier) / 10, unsigned(options.RaytracingTier) % 10);
    }
    SystemLibrary d3d12{L"d3d12.dll"}, dxgi{L"dxgi.dll"};
    StaticAccelerationScene dxrScene;
    RasterPipeline raster;
    StaticMeshUploadBatch geometryUpload;
    ComPtr<ID3D12Resource> vertices, indices, depth;
    ComPtr<ID3D12DescriptorHeap> dsv;
    const IGame_Level* sceneLevel = nullptr;
    std::vector<LevelGeometry::Part> submeshes;
    D3D12_VERTEX_BUFFER_VIEW vertexView{};
    D3D12_INDEX_BUFFER_VIEW indexView{};

    bool CreateDepth(UINT w, UINT h)
    {
        D3D12_DESCRIPTOR_HEAP_DESC view{};
        view.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
        view.NumDescriptors = 1;
        if (!dsv && FAILED(device->CreateDescriptorHeap(&view, IID_PPV_ARGS(dsv.GetAddressOf())))) return false;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        heap.CreationNodeMask = heap.VisibleNodeMask = 1;
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = w;
        desc.Height = h;
        desc.DepthOrArraySize = desc.MipLevels = desc.SampleDesc.Count = 1;
        desc.Format = DXGI_FORMAT_D32_FLOAT;
        desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        D3D12_CLEAR_VALUE clear{};
        clear.Format = desc.Format;
        clear.DepthStencil.Depth = 1.f;
        if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
            D3D12_RESOURCE_STATE_DEPTH_WRITE, &clear, IID_PPV_ARGS(depth.ReleaseAndGetAddressOf())))) return false;
        device->CreateDepthStencilView(depth.Get(), nullptr, dsv->GetCPUDescriptorHandleForHeapStart());
        return true;
    }
    UINT64 dxrPending = 0;
    UINT64 firstSceneFrame = 0;
    bool sceneFrameReported = false;
    HWND window = nullptr;
    HANDLE event = nullptr;
    bool subscribed = false;
    UINT width = 0, height = 0, stride = 0;
    UINT64 serial = 0;
    std::array<UINT64, Buffers> inFlight{};
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<IDXGISwapChain3> swap;
    ComPtr<ID3D12DescriptorHeap> rtv;
    ComPtr<ID3D12GraphicsCommandList> list;
    ComPtr<ID3D12Fence> fence;
    std::array<ComPtr<ID3D12CommandAllocator>, Buffers> allocators;
    std::array<ComPtr<ID3D12Resource>, Buffers> targets;

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM w, LPARAM l)
    {
        if (message == WM_CLOSE) { ShowWindow(hwnd, SW_HIDE); return 0; }
        return DefWindowProcW(hwnd, message, w, l);
    }

    bool CreateWindowAndSwapchain(IDXGIFactory4* factory)
    {
        WNDCLASSW klass{};
        klass.lpfnWndProc = WindowProc;
        klass.hInstance = GetModuleHandleW(nullptr);
        klass.lpszClassName = L"ModeIX.R5.Preview";
        if (!RegisterClassW(&klass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
        window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, klass.lpszClassName, L"Mode-IX R5 | DX12 presentation test",
            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 960, 560, nullptr, nullptr, klass.hInstance, nullptr);
        RECT rect{};
        if (!window || !GetClientRect(window, &rect)) return false;
        width = UINT(rect.right);
        height = UINT(rect.bottom);
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = width;
        desc.Height = height;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = Buffers;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        ComPtr<IDXGISwapChain1> base;
        if (FAILED(factory->CreateSwapChainForHwnd(queue.Get(), window, &desc, nullptr, nullptr, base.GetAddressOf())) ||
            FAILED(base.As(&swap))) return false;
        factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
        return true;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE Handle(UINT i) const
    {
        auto handle = rtv->GetCPUDescriptorHandleForHeapStart();
        handle.ptr += SIZE_T(i) * stride;
        return handle;
    }

    bool BuildTargets()
    {
        for (UINT i = 0; i < Buffers; ++i)
        {
            if (FAILED(swap->GetBuffer(i, IID_PPV_ARGS(targets[i].ReleaseAndGetAddressOf())))) return false;
            device->CreateRenderTargetView(targets[i].Get(), nullptr, Handle(i));
        }
        return true;
    }

    bool WaitIdle(DWORD timeout = 1500)
    {
        if (!queue || !fence || !event) return true;
        const UINT64 value = ++serial;
        if (FAILED(queue->Signal(fence.Get(), value))) return false;
        if (FAILED(device->GetDeviceRemovedReason())) return false;
        if (FenceReached(fence->GetCompletedValue(), value)) return true;
        if (timeout == INFINITE)
            return SUCCEEDED(fence->SetEventOnCompletion(value, nullptr)) && FenceReached(fence->GetCompletedValue(), value);
        if (FAILED(fence->SetEventOnCompletion(value, event))) return false;
        const auto started = GetTickCount64();
        DWORD remaining = timeout;
        for (;;)
        {
            if (WaitForSingleObject(event, remaining) != WAIT_OBJECT_0) return false;
            const auto completed = fence->GetCompletedValue();
            if (FenceReached(completed, value)) return true;
            const auto elapsed = GetTickCount64() - started;
            if (completed == UINT64_MAX || elapsed >= timeout) return false;
            // A previous timed-out wait can signal the shared event.
            remaining = timeout - DWORD(elapsed);
        }
    }

    bool Draw(UINT w, UINT h)
    {
        if (FAILED(device->GetDeviceRemovedReason())) return false;
        if (width != w || height != h)
        {
            if (!WaitIdle()) return false;
            for (auto& target : targets) target.Reset();
            if (FAILED(swap->ResizeBuffers(Buffers, w, h, DXGI_FORMAT_R8G8B8A8_UNORM, 0)) || !BuildTargets()) return false;
            if (!CreateDepth(w, h)) return false;
            width = w;
            height = h;
            inFlight.fill(0);
        }
        const UINT index = swap->GetCurrentBackBufferIndex();
        const auto completed = fence->GetCompletedValue();
        if (completed == UINT64_MAX) return false;
        if (!FenceReached(completed, inFlight[index])) return true;
        if (FAILED(allocators[index]->Reset()) || FAILED(list->Reset(allocators[index].Get(), nullptr))) return false;
        D3D12_RESOURCE_BARRIER transition{};
        transition.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        transition.Transition.pResource = targets[index].Get();
        transition.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        transition.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        transition.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
        list->ResourceBarrier(1, &transition);
        const float background[] = {.02f, .04f, .065f, 1.f};
        const auto handle = Handle(index);
        list->ClearRenderTargetView(handle, background, 0, nullptr);
        if (vertices && indices)
        {
            const auto depthHandle = dsv->GetCPUDescriptorHandleForHeapStart();
            list->ClearDepthStencilView(depthHandle, D3D12_CLEAR_FLAG_DEPTH, 1.f, 0, 0, nullptr);
            // seqFrame runs before Device rebuilds its cached full transform.
            Fmatrix viewProjection;
            viewProjection.mul(Device.mProject, Device.mView);
            raster.Draw(list.Get(), handle, width, height, depthHandle, viewProjection, vertexView, indexView);
        }
        transition.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        transition.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        list->ResourceBarrier(1, &transition);
        if (FAILED(list->Close())) return false;
        ID3D12CommandList* commands[] = {list.Get()};
        queue->ExecuteCommandLists(1, commands);
        const HRESULT presented = swap->Present(0, DXGI_PRESENT_DO_NOT_WAIT);
        inFlight[index] = ++serial;
        if (FAILED(queue->Signal(fence.Get(), serial))) return false;
        if (presented == S_OK && vertices && !sceneFrameReported && !firstSceneFrame)
            firstSceneFrame = serial;
        return SUCCEEDED(presented) || presented == DXGI_ERROR_WAS_STILL_DRAWING;
    }

public:
    bool Active() const { return subscribed; }

    static void OnLevelUnloading(const IGame_Level* level)
    {
        if (activePreview && activePreview->sceneLevel == level) activePreview->Stop();
    }

    void LoadStaticLevel(bool buildAcceleration)
    {
        if (!Active() || !g_pGameLevel || !g_pGameLevel->bReady) { Msg("! R5: open the preview with a level loaded first"); return; }
        LevelGeometry mesh;
        const char* error = mesh.Load();
        LogAdapter();
        Msg("* R5 level: %u visuals (%u supported, %u skipped), %u VB, %u IB",
            mesh.found, UINT(mesh.parts.size()), mesh.skipped, mesh.vertexBuffers, mesh.indexBuffers);
        if (error) { Msg("! R5 level: %s", error); return; }
        const UINT vbBytes = UINT(mesh.positions.size() * sizeof(float));
        const UINT ibBytes = UINT(mesh.indices.size() * sizeof(UINT));
        if (!WaitIdle()) { Msg("! R5: previous-scene fence failed; keeping current geometry"); return; }
        geometryUpload.Retire(fence->GetCompletedValue());
        const std::array<StaticMeshUploadBatch::Input, 2> inputs{{
            {mesh.positions.data(), vbBytes, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER},
            {mesh.indices.data(), ibBytes, D3D12_RESOURCE_STATE_INDEX_BUFFER}}};
        std::array<Buffer, 2> gpu;
        StaticMeshUploadBatch upload;
        if (!upload.Record(device.Get(), inputs, gpu))
        {
            Msg("! R5: static geometry upload recording failed; keeping current geometry");
            LogMemory();
            return;
        }
        vertices = std::move(gpu[0]);
        indices = std::move(gpu[1]);
        vertexView = {vertices->GetGPUVirtualAddress(), vbBytes, 3 * sizeof(float)};
        indexView = {indices->GetGPUVirtualAddress(), ibBytes, DXGI_FORMAT_R32_UINT};
        geometryUpload = std::move(upload);
        const HRESULT submitted = geometryUpload.Submit(queue.Get(), fence.Get(), ++serial);
        if (FAILED(submitted))
        {
            Msg("! R5: static upload fence signal failed (0x%08X)", unsigned(submitted));
            Stop();
            return;
        }
        LogMemory();
        sceneLevel = g_pGameLevel;
        firstSceneFrame = 0;
        sceneFrameReported = false;
        Msg("* R5 level: queued default-heap upload of %u submeshes, %u vertices, %u triangles",
            UINT(mesh.parts.size()), UINT(mesh.positions.size()/3), UINT(mesh.indices.size()/3));
        submeshes = std::move(mesh.parts);
        if (buildAcceleration)
            BuildDxrMesh(mesh.positions.data(), UINT(mesh.positions.size()/3), mesh.indices.data(), UINT(mesh.indices.size()));
    }

    void BuildDxrSmokeScene()
    {
        constexpr float positions[] = {-.75f, -.5f, 0.f, -.75f, .5f, 0.f,
            .75f, .5f, 0.f, .75f, -.5f, 0.f};
        constexpr UINT indices[] = {0, 1, 2, 0, 2, 3};
        BuildDxrMesh(positions, 4, indices, 6);
    }

    void BuildDxrMesh(const float* positions, UINT vertexCount, const UINT* indices, UINT indexCount)
    {
        if (!Active() || dxrPending)
        {
            Msg("! R5 DXR: start r5_preview first; a build must not already be pending");
            return;
        }
        D3D12_FEATURE_DATA_D3D12_OPTIONS5 options{};
        ComPtr<ID3D12Device5> dxrDevice;
        ComPtr<ID3D12GraphicsCommandList4> dxrList;
        if (FAILED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options, sizeof(options))) ||
            options.RaytracingTier < D3D12_RAYTRACING_TIER_1_0 || FAILED(device.As(&dxrDevice)) || FAILED(list.As(&dxrList)))
        {
            Msg("! R5 DXR: preview adapter does not support DXR 1.0");
            return;
        }
        if (!WaitIdle() || FAILED(allocators[0]->Reset()) || FAILED(list->Reset(allocators[0].Get(), nullptr)))
        {
            Msg("! R5 DXR: command setup failed");
            Stop();
            return;
        }
        // WaitIdle completed before replacing the previous acceleration resources.
        dxrScene = {};
        const bool recorded = dxrScene.RecordMesh(dxrDevice.Get(), dxrList.Get(), positions, vertexCount, indices, indexCount);
        if (FAILED(list->Close()) || !recorded)
        {
            Msg("! R5 DXR: could not record acceleration structures");
            Stop();
            return;
        }
        ID3D12CommandList* commands[] = {list.Get()};
        queue->ExecuteCommandLists(1, commands);
        const UINT64 value = ++serial;
        if (FAILED(queue->Signal(fence.Get(), value)))
        {
            Msg("! R5 DXR: submission fence failed");
            Stop();
            return;
        }
        inFlight[0] = value;
        dxrPending = value;
        Msg("* R5 DXR: submitted %u triangles and single-instance TLAS", (indexCount ? indexCount : vertexCount) / 3);
    }


    bool Start()
    {
        if (subscribed) return true;
        const auto createDevice = d3d12.Find<decltype(&D3D12CreateDevice)>("D3D12CreateDevice");
        const auto createFactory = dxgi.Find<decltype(&CreateDXGIFactory1)>("CreateDXGIFactory1");
        ComPtr<IDXGIFactory4> factory;
        if (!createDevice || !createFactory) { Msg("! R5: D3D12 or DXGI runtime unavailable"); return false; }
        const HRESULT factoryResult = createFactory(IID_PPV_ARGS(factory.GetAddressOf()));
        if (FAILED(factoryResult)) { Msg("! R5: DXGI factory failed (0x%08X)", unsigned(factoryResult)); return false; }
        const auto tryAdapter = [&](IDXGIAdapter1* adapter)
        {
            DXGI_ADAPTER_DESC1 desc{};
            if (FAILED(adapter->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) return false;
            const HRESULT hr = createDevice(adapter, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(device.ReleaseAndGetAddressOf()));
            if (FAILED(hr))
            {
                Msg("! R5: adapter [%04X:%04X] cannot create D3D12 FL11_0 device (0x%08X)",
                    desc.VendorId, desc.DeviceId, unsigned(hr));
                return false;
            }
            adapterDesc = desc;
            adapter->QueryInterface(IID_PPV_ARGS(memoryAdapter.ReleaseAndGetAddressOf()));
            return true;
        };
        // Query the active device, not the display-mode enumerator. D3D9 does
        // not expose IDXGIDevice, so it follows the explicitly logged fallback.
        ComPtr<IDXGIDevice> gameDevice;
        ComPtr<IDXGIAdapter> gameAdapter;
        DXGI_ADAPTER_DESC gameDesc{};
        auto* gameUnknown = static_cast<IUnknown*>(Device.GetRenderDevice());
        if (gameUnknown && SUCCEEDED(gameUnknown->QueryInterface(IID_PPV_ARGS(gameDevice.GetAddressOf()))) &&
            SUCCEEDED(gameDevice->GetAdapter(gameAdapter.GetAddressOf())) && SUCCEEDED(gameAdapter->GetDesc(&gameDesc)))
        {
            ComPtr<IDXGIAdapter1> match;
            if (SUCCEEDED(factory->EnumAdapterByLuid(gameDesc.AdapterLuid, IID_PPV_ARGS(match.GetAddressOf()))) && tryAdapter(match.Get()))
                Msg("* R5: matched active game renderer adapter LUID");
        }
        if (!device)
        {
            Msg("* R5: game adapter unavailable for D3D12; trying hardware adapters in DXGI order");
            for (UINT i = 0; ; ++i)
            {
                ComPtr<IDXGIAdapter1> adapter;
                if (FAILED(factory->EnumAdapters1(i, adapter.GetAddressOf())) || tryAdapter(adapter.Get())) break;
            }
        }
        if (!device) { Msg("! R5: no D3D12-capable hardware adapter found"); return false; }
        LogAdapter();
        D3D12_COMMAND_QUEUE_DESC desc{};
        D3D12_DESCRIPTOR_HEAP_DESC heap{};
        heap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        heap.NumDescriptors = Buffers;
        if (!device || FAILED(device->CreateCommandQueue(&desc, IID_PPV_ARGS(queue.GetAddressOf()))) ||
            !CreateWindowAndSwapchain(factory.Get()) || FAILED(device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(rtv.GetAddressOf())))) return false;
        stride = device->GetDescriptorHandleIncrementSize(heap.Type);
        if (!BuildTargets() || !CreateDepth(width, height) || !raster.Create(device.Get(), d3d12)) return false;
        for (auto& allocator : allocators)
            if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(allocator.GetAddressOf())))) return false;
        if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocators[0].Get(), nullptr, IID_PPV_ARGS(list.GetAddressOf()))) ||
            FAILED(list->Close()) || FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf())))) return false;
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event) return false;
        ShowWindow(window, SW_SHOWNOACTIVATE);
        subscribed = true;
        activePreview = this;
        Device.seqFrame.Add(this, REG_PRIORITY_LOW);
        Device.seqAppEnd.Add(this);
        return true;
    }

    void Stop()
    {
        if (subscribed)
        {
            Device.seqFrame.Remove(this);
            Device.seqAppEnd.Remove(this);
            subscribed = false;
        }
        if (activePreview == this) activePreview = nullptr;
        if (!WaitIdle(INFINITE)) Msg("! R5: queue drain failed during teardown");
        sceneLevel = nullptr;
        firstSceneFrame = 0;
        sceneFrameReported = false;
        submeshes.clear();
        geometryUpload = {};
        vertices.Reset();
        indices.Reset();
        depth.Reset();
        dsv.Reset();
        for (auto& target : targets) target.Reset();
        for (auto& allocator : allocators) allocator.Reset();
        list.Reset();
        dxrScene = {};
        dxrPending = 0;
        raster = {};
        rtv.Reset();
        swap.Reset();
        queue.Reset();
        fence.Reset();
        device.Reset();
        memoryAdapter.Reset();
        if (event) { CloseHandle(event); event = nullptr; }
        if (window) { DestroyWindow(window); window = nullptr; }
        serial = 0;
        inFlight.fill(0);
    }

    void OnFrame() override
    {
        if ((sceneLevel && (sceneLevel != g_pGameLevel || !sceneLevel->bReady)) || !IsWindowVisible(window)) { Stop(); return; }
        const auto completed = fence->GetCompletedValue();
        if (completed == UINT64_MAX || FAILED(device->GetDeviceRemovedReason()))
        {
            Msg("! R5: D3D12 device removed (0x%08X)", unsigned(device->GetDeviceRemovedReason()));
            Stop();
            return;
        }
        if (geometryUpload.Retire(completed)) Msg("* R5 level: geometry copy complete; upload heaps released");
        if (dxrPending && FenceReached(completed, dxrPending))
        {
            Msg("* R5 DXR: BLAS/TLAS build fence completed (no rays dispatched)");
            dxrScene.ReleaseBuildInputs();
            dxrPending = 0;
        }
        if (firstSceneFrame && FenceReached(completed, firstSceneFrame))
        {
            Msg("* R5 level: first indexed frame accepted by Present and GPU fence completed");
            sceneFrameReported = true;
            firstSceneFrame = 0;
        }
        if (IsIconic(window)) return;
        RECT rect{};
        if (GetClientRect(window, &rect) && rect.right && rect.bottom && !Draw(UINT(rect.right), UINT(rect.bottom)))
        {
            Msg("! R5 preview: DX12 submission, presentation or resize failed");
            Stop();
        }
    }
    void OnAppEnd() override { Stop(); }
};
}
#endif
