#pragma once

#ifdef _WIN32
#include "R5Buffers.h"
#include "R5FencePolicy.h"
#include <array>

namespace R5
{
// One batch owns the command storage and upload heaps until the graphics
// queue reaches its signal. Consumers on that queue need no CPU wait.
class StaticMeshUploadBatch
{
    Buffer staging[2];
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> list;
    UINT64 completion = 0;

public:
    struct Input { const void* data; UINT bytes; D3D12_RESOURCE_STATES readState; };

    bool Record(ID3D12Device* device, const std::array<Input, 2>& inputs, std::array<Buffer, 2>& outputs)
    {
        if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(allocator.GetAddressOf()))) ||
            FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr,
                IID_PPV_ARGS(list.GetAddressOf())))) return false;
        D3D12_RESOURCE_BARRIER barriers[2]{};
        for (unsigned i = 0; i < inputs.size(); ++i)
        {
            const auto& input = inputs[i];
            if (!UploadBuffer(device, input.data, input.bytes, staging[i]) ||
                !AllocateBuffer(device, input.bytes, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COPY_DEST,
                    D3D12_RESOURCE_FLAG_NONE, outputs[i])) return false;
            list->CopyBufferRegion(outputs[i].Get(), 0, staging[i].Get(), 0, input.bytes);
            barriers[i].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barriers[i].Transition = {outputs[i].Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                D3D12_RESOURCE_STATE_COPY_DEST, input.readState};
        }
        list->ResourceBarrier(UINT(inputs.size()), barriers);
        return SUCCEEDED(list->Close());
    }

    HRESULT Submit(ID3D12CommandQueue* queue, ID3D12Fence* fence, UINT64 value)
    {
        ID3D12CommandList* commands[] = {list.Get()};
        queue->ExecuteCommandLists(1, commands);
        const HRESULT result = queue->Signal(fence, value);
        if (SUCCEEDED(result)) completion = value;
        return result;
    }

    bool Retire(UINT64 completed)
    {
        if (!completion || !FenceReached(completed, completion)) return false;
        *this = {};
        return true;
    }
};
}
#endif
