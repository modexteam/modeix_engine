#pragma once

#ifdef _WIN32
#include "R5Capabilities.h"
#include <cstring>

namespace R5
{
// First native R5 scene primitive. Resources must outlive GPU submission.
class AccelerationSmokeScene
{
    using Buffer = Microsoft::WRL::ComPtr<ID3D12Resource>;
    Buffer vertices, instances, bottom, top, bottomScratch, topScratch;

    static bool Allocate(ID3D12Device* device, UINT64 size, D3D12_HEAP_TYPE type,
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

    static bool Upload(ID3D12Device* device, const void* data, SIZE_T bytes, Buffer& buffer)
    {
        if (!Allocate(device, bytes, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ,
            D3D12_RESOURCE_FLAG_NONE, buffer)) return false;
        const D3D12_RANGE noRead{0, 0};
        void* mapped = nullptr;
        if (FAILED(buffer->Map(0, &noRead, &mapped))) return false;
        std::memcpy(mapped, data, bytes);
        const D3D12_RANGE written{0, bytes};
        buffer->Unmap(0, &written);
        return true;
    }

    static bool PrepareBuild(ID3D12Device5* device, D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC& build,
        Buffer& result, Buffer& scratch)
    {
        D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO info{};
        device->GetRaytracingAccelerationStructurePrebuildInfo(&build.Inputs, &info);
        constexpr auto uav = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        if (!Allocate(device, info.ResultDataMaxSizeInBytes, D3D12_HEAP_TYPE_DEFAULT,
                D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE, uav, result) ||
            !Allocate(device, info.ScratchDataSizeInBytes, D3D12_HEAP_TYPE_DEFAULT,
                D3D12_RESOURCE_STATE_UNORDERED_ACCESS, uav, scratch)) return false;
        build.DestAccelerationStructureData = result->GetGPUVirtualAddress();
        build.ScratchAccelerationStructureData = scratch->GetGPUVirtualAddress();
        return true;
    }

public:
    bool Record(ID3D12Device5* device, ID3D12GraphicsCommandList4* commands)
    {
        const float points[3][3] = {{-.75f, -.5f, 0.f}, {0.f, .75f, 0.f}, {.75f, -.5f, 0.f}};
        if (!Upload(device, points, sizeof(points), vertices)) return false;
        D3D12_RAYTRACING_GEOMETRY_DESC geometry{};
        geometry.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
        geometry.Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
        geometry.Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
        geometry.Triangles.VertexCount = 3;
        geometry.Triangles.VertexBuffer = {vertices->GetGPUVirtualAddress(), sizeof(points[0])};
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC blas{};
        blas.Inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
        blas.Inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
        blas.Inputs.NumDescs = 1;
        blas.Inputs.pGeometryDescs = &geometry;
        if (!PrepareBuild(device, blas, bottom, bottomScratch)) return false;

        D3D12_RAYTRACING_INSTANCE_DESC instance{};
        instance.Transform[0][0] = instance.Transform[1][1] = instance.Transform[2][2] = 1.f;
        instance.InstanceMask = 0xff;
        instance.AccelerationStructure = bottom->GetGPUVirtualAddress();
        if (!Upload(device, &instance, sizeof(instance), instances)) return false;
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC tlas{};
        tlas.Inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
        tlas.Inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
        tlas.Inputs.NumDescs = 1;
        tlas.Inputs.InstanceDescs = instances->GetGPUVirtualAddress();
        if (!PrepareBuild(device, tlas, top, topScratch)) return false;

        commands->BuildRaytracingAccelerationStructure(&blas, 0, nullptr);
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        barrier.UAV.pResource = bottom.Get();
        commands->ResourceBarrier(1, &barrier);
        commands->BuildRaytracingAccelerationStructure(&tlas, 0, nullptr);
        barrier.UAV.pResource = top.Get();
        commands->ResourceBarrier(1, &barrier);
        return true;
    }
};
}
#endif
