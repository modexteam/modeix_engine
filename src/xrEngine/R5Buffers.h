#pragma once

#ifdef _WIN32
#include "R5Capabilities.h"
#include <cstring>

namespace R5
{
using Buffer = Microsoft::WRL::ComPtr<ID3D12Resource>;

inline bool AllocateBuffer(ID3D12Device* device, UINT64 size, D3D12_HEAP_TYPE type,
    D3D12_RESOURCE_STATES state, D3D12_RESOURCE_FLAGS flags, Buffer& buffer)
{
    if (!size) return false;
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = type;
    heap.CreationNodeMask = heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = size;
    desc.Height = desc.DepthOrArraySize = desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = flags;
    return SUCCEEDED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &desc, state, nullptr, IID_PPV_ARGS(buffer.ReleaseAndGetAddressOf())));
}

inline bool UploadBuffer(ID3D12Device* device, const void* data, SIZE_T bytes, Buffer& buffer)
{
    if (!AllocateBuffer(device, bytes, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ,
        D3D12_RESOURCE_FLAG_NONE, buffer)) return false;
    const D3D12_RANGE noRead{0, 0};
    void* mapped = nullptr;
    if (FAILED(buffer->Map(0, &noRead, &mapped))) return false;
    std::memcpy(mapped, data, bytes);
    const D3D12_RANGE written{0, bytes};
    buffer->Unmap(0, &written);
    return true;
}
}
#endif
