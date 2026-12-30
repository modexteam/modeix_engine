#pragma once

#ifdef _WIN32
#include "R5Capabilities.h"
#include <d3dcompiler.h>
#include <climits>

namespace R5
{
// Static level position/depth pass. Derivative normals deliberately do not
// stand in for the legacy material and texture binding path.
class RasterPipeline
{
    Microsoft::WRL::ComPtr<ID3D12RootSignature> root;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipeline;

public:
    bool Create(ID3D12Device* device, const SystemLibrary& runtime)
    {
        using Microsoft::WRL::ComPtr;
        const SystemLibrary compiler(L"d3dcompiler_47.dll");
        const auto compile = compiler.Find<decltype(&D3DCompile)>("D3DCompile");
        const auto serialize = runtime.Find<decltype(&D3D12SerializeRootSignature)>("D3D12SerializeRootSignature");
        if (!compile || !serialize)
        {
            Msg("! R5 raster: system shader compiler or root serializer unavailable");
            return false;
        }
        constexpr char source[] = R"(
cbuffer Camera : register(b0) { row_major float4x4 viewProjection; };
struct Vertex { float4 position : SV_Position; float3 world : TEXCOORD0; };
Vertex vertex_main(float3 position : POSITION)
{
    Vertex result;
    result.position = mul(float4(position, 1), viewProjection);
    result.world = position;
    return result;
}
float4 pixel_main(Vertex input) : SV_Target
{
    float3 normal = normalize(cross(ddx(input.world), ddy(input.world)));
    return float4(float3(0.55, 0.64, 0.73) * (0.25 + 0.75 * abs(dot(normal, float3(0.36, 0.8, 0.48)))), 1);
}
)";
        const auto build = [&](const char* entry, const char* profile, ComPtr<ID3DBlob>& shader)
        {
            ComPtr<ID3DBlob> errors;
            const HRESULT hr = compile(source, sizeof(source) - 1, "R5Raster", nullptr, nullptr, entry, profile,
                D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, shader.GetAddressOf(), errors.GetAddressOf());
            if (FAILED(hr))
                Msg("! R5 raster: %s compilation failed (0x%08X): %s", entry, unsigned(hr),
                    errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no compiler diagnostics");
            return SUCCEEDED(hr);
        };
        ComPtr<ID3DBlob> vs, ps, signature;
        if (!build("vertex_main", "vs_5_0", vs) || !build("pixel_main", "ps_5_0", ps)) return false;
        D3D12_ROOT_PARAMETER camera{};
        camera.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        camera.Constants.Num32BitValues = 16;
        camera.ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
        const D3D12_ROOT_SIGNATURE_DESC rootDesc{1, &camera, 0, nullptr,
            D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
        HRESULT hr = serialize(&rootDesc, D3D_ROOT_SIGNATURE_VERSION_1, signature.GetAddressOf(), nullptr);
        if (SUCCEEDED(hr))
            hr = device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(),
                IID_PPV_ARGS(root.ReleaseAndGetAddressOf()));
        if (FAILED(hr))
        {
            Msg("! R5 raster: root signature failed (0x%08X)", unsigned(hr));
            return false;
        }
        D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
        desc.pRootSignature = root.Get();
        desc.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
        desc.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
        auto& target = desc.BlendState.RenderTarget[0];
        target.SrcBlend = target.SrcBlendAlpha = D3D12_BLEND_ONE;
        target.DestBlend = target.DestBlendAlpha = D3D12_BLEND_ZERO;
        target.BlendOp = target.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        target.LogicOp = D3D12_LOGIC_OP_NOOP;
        target.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        desc.SampleMask = UINT_MAX;
        desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        desc.RasterizerState.DepthClipEnable = TRUE;
        desc.DepthStencilState.DepthEnable = TRUE;
        desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
        desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
        desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
        const D3D12_INPUT_ELEMENT_DESC input{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0};
        desc.InputLayout = {&input, 1};
        const D3D12_DEPTH_STENCILOP_DESC stencil{D3D12_STENCIL_OP_KEEP, D3D12_STENCIL_OP_KEEP,
            D3D12_STENCIL_OP_KEEP, D3D12_COMPARISON_FUNC_ALWAYS};
        desc.DepthStencilState.FrontFace = desc.DepthStencilState.BackFace = stencil;
        desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        desc.NumRenderTargets = 1;
        desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        hr = device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(pipeline.ReleaseAndGetAddressOf()));
        if (FAILED(hr)) Msg("! R5 raster: graphics PSO failed (0x%08X)", unsigned(hr));
        return SUCCEEDED(hr);
    }

    void Draw(ID3D12GraphicsCommandList* commands, D3D12_CPU_DESCRIPTOR_HANDLE target, UINT width, UINT height,
        D3D12_CPU_DESCRIPTOR_HANDLE depth, const Fmatrix& camera, const D3D12_VERTEX_BUFFER_VIEW& vertices,
        const D3D12_INDEX_BUFFER_VIEW& indices) const
    {
        const D3D12_VIEWPORT viewport{0.f, 0.f, float(width), float(height), 0.f, 1.f};
        const D3D12_RECT scissor{0, 0, LONG(width), LONG(height)};
        commands->SetGraphicsRootSignature(root.Get());
        commands->SetPipelineState(pipeline.Get());
        commands->RSSetViewports(1, &viewport);
        commands->RSSetScissorRects(1, &scissor);
        commands->OMSetRenderTargets(1, &target, FALSE, &depth);
        commands->SetGraphicsRoot32BitConstants(0, 16, camera.m, 0);
        commands->IASetVertexBuffers(0, 1, &vertices);
        commands->IASetIndexBuffer(&indices);
        commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commands->DrawIndexedInstanced(indices.SizeInBytes / sizeof(UINT), 1, 0, 0, 0);
    }
};
}
#endif
