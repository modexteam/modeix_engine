#pragma once

#ifdef _WIN32
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

namespace R5
{
// Load the system runtime on demand. Older Windows builds can still launch
// Mode-IX and use existing renderers without a D3D12 import dependency.
class SystemLibrary
{
public:
    explicit SystemLibrary(const wchar_t* name) : handle(LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {}
    ~SystemLibrary() { if (handle) FreeLibrary(handle); }
    SystemLibrary(const SystemLibrary&) = delete;
    SystemLibrary& operator=(const SystemLibrary&) = delete;

    template <class T>
    T Find(const char* name) const { return handle ? reinterpret_cast<T>(GetProcAddress(handle, name)) : nullptr; }

private:
    HMODULE handle;
};

inline void PrintCapabilities()
{
    using Microsoft::WRL::ComPtr;
    const SystemLibrary d3d12(L"d3d12.dll"), dxgi(L"dxgi.dll");
    const auto createDevice = d3d12.Find<decltype(&D3D12CreateDevice)>("D3D12CreateDevice");
    const auto createFactory = dxgi.Find<decltype(&CreateDXGIFactory1)>("CreateDXGIFactory1");
    if (!createDevice || !createFactory)
    {
        Msg("! R5 probe: Windows D3D12 or DXGI runtime is unavailable");
        return;
    }
    ComPtr<IDXGIFactory1> factory;
    if (const HRESULT hr = createFactory(IID_PPV_ARGS(factory.GetAddressOf())); FAILED(hr))
    {
        Msg("! R5 probe: DXGI factory creation failed (0x%08X)", unsigned(hr));
        return;
    }
    Msg("* R5 capability probe (diagnostic only; does not switch renderers)");
    unsigned hardwareCount = 0;
    for (UINT i = 0; ; ++i)
    {
        ComPtr<IDXGIAdapter1> adapter;
        const HRESULT enumerated = factory->EnumAdapters1(i, adapter.GetAddressOf());
        if (enumerated == DXGI_ERROR_NOT_FOUND) break;
        if (FAILED(enumerated))
        {
            Msg("! R5 probe: adapter enumeration failed (0x%08X)", unsigned(enumerated));
            break;
        }
        DXGI_ADAPTER_DESC1 desc{};
        if (FAILED(adapter->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
        ++hardwareCount;
        char name[512]{};
        if (!WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name), nullptr, nullptr))
            name[0] = '\0';
        Msg("* Adapter %u: %s [%04X:%04X], %u MiB dedicated", i, name[0] ? name : "Unknown",
            desc.VendorId, desc.DeviceId, unsigned(desc.DedicatedVideoMemory / (1024ull * 1024ull)));
        ComPtr<ID3D12Device> device;
        const HRESULT hr = createDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(device.GetAddressOf()));
        if (FAILED(hr))
        {
            Msg("!   D3D12 device unavailable (0x%08X)", unsigned(hr));
            continue;
        }
        D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0, D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };
        D3D12_FEATURE_DATA_FEATURE_LEVELS featureLevels{ 4, levels, D3D_FEATURE_LEVEL_11_0 };
        if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &featureLevels, sizeof(featureLevels))))
            Msg("*   D3D12 device OK; feature level %u_%u", unsigned(featureLevels.MaxSupportedFeatureLevel) >> 12,
                (unsigned(featureLevels.MaxSupportedFeatureLevel) >> 8) & 0xF);
        else
            Msg("*   D3D12 device OK; maximum feature level not reported");
        D3D12_FEATURE_DATA_SHADER_MODEL shaderModel{ D3D_SHADER_MODEL_6_0 };
        const bool sm6 = SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &shaderModel, sizeof(shaderModel))) &&
            shaderModel.HighestShaderModel >= D3D_SHADER_MODEL_6_0;
        D3D12_FEATURE_DATA_D3D12_OPTIONS5 options{};
        const bool dxrQueried = SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options, sizeof(options)));
        const char* dxr = !dxrQueried ? "not reported" : options.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1 ? "1.1 or newer" :
            options.RaytracingTier >= D3D12_RAYTRACING_TIER_1_0 ? "1.0" : "unavailable";
        Msg("*   Shader Model 6.0: %s; DXR: %s", sm6 ? "yes" : "not reported", dxr);
    }
    if (!hardwareCount) Msg("! R5 probe: no hardware DXGI adapters found");
}
}
#endif
