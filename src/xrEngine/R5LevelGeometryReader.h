#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <utility>

namespace R5
{
// Little-endian X-Ray wire format. Independent of FS, D3D headers and GPU.
struct GeometryBytes
{
    const std::uint8_t* data = nullptr;
    std::size_t size = 0;

    bool Take(std::size_t n, GeometryBytes& out)
    {
        if (n > size || !data) return false;
        out = {data, n};
        data += n;
        size -= n;
        return true;
    }
    bool U32(std::uint32_t& out)
    {
        GeometryBytes bytes;
        if (!Take(4, bytes)) return false;
        out = Word(bytes.data) | (Word(bytes.data + 2) << 16);
        return true;
    }
    static std::uint32_t Word(const std::uint8_t* p) { return p[0] | (std::uint32_t(p[1]) << 8); }
    bool Chunk(std::uint32_t& id, GeometryBytes& payload)
    {
        std::uint32_t length;
        return U32(id) && U32(length) && Take(length, payload);
    }
    bool Find(std::uint32_t id, GeometryBytes& payload) const
    {
        auto cursor = *this;
        while (cursor.size)
        {
            std::uint32_t found;
            GeometryBytes chunk;
            if (!cursor.Chunk(found, chunk)) return false;
            if (found == id) { payload = chunk; return true; }
        }
        return false;
    }
};

struct LevelMeshData
{
    struct Part { std::uint32_t id, first, count, shader; float bounds[10]; };
    std::vector<float> positions;
    std::vector<std::uint32_t> indices;
    std::vector<Part> parts;
    std::uint32_t found = 0, skipped = 0, vertexBuffers = 0, indexBuffers = 0;
};

inline const char* ReadLevelMesh(GeometryBytes level, GeometryBytes geom, LevelMeshData& output)
{
    constexpr std::uint32_t visualsId = 3, vertexId = 9, indexId = 10, headerId = 1, containerId = 21;
    constexpr std::uint32_t maxBuffers = 4096, maxVertices = 4000000, maxIndices = 12000000;
    LevelMeshData result;
    GeometryBytes visuals, vb, ib;
    if (!level.Find(visualsId, visuals) || !geom.Find(vertexId, vb) || !geom.Find(indexId, ib))
        return "missing, compressed or truncated level visual/VB/IB chunk";
    struct View { GeometryBytes bytes; std::uint32_t count, stride, offset; };
    std::vector<View> vertices, indices;
    constexpr std::uint32_t noPosition = 0xffffffffu;
    constexpr std::uint32_t sizes[] = {4,8,12,16,4,4,4,8,4,4,8,4,8,4,4,4,8};
    if (!vb.U32(result.vertexBuffers) || result.vertexBuffers > maxBuffers) return "invalid VB count";
    for (std::uint32_t i = 0; i < result.vertexBuffers; ++i)
    {
        View view{{}, 0, 0, noPosition};
        bool end = false;
        for (unsigned j = 0; j <= 64; ++j)
        {
            GeometryBytes e;
            if (!vb.Take(8, e)) break;
            const auto stream = GeometryBytes::Word(e.data), offset = GeometryBytes::Word(e.data + 2);
            const auto type = e.data[4];
            if (stream == 255 && type == 17) { end = true; break; }
            if (stream != 0 || type >= sizeof(sizes)/sizeof(*sizes)) return "unsupported vertex declaration";
            const auto next = offset + sizes[type];
            if (next > view.stride) view.stride = next;
            if (type == 2 && e.data[5] == 0 && e.data[6] == 0 && e.data[7] == 0) view.offset = offset;
        }
        if (!end || !view.stride || !vb.U32(view.count) || view.count > vb.size / view.stride ||
            !vb.Take(std::size_t(view.count) * view.stride, view.bytes)) return "invalid VB stride or payload";
        vertices.push_back(view);
    }
    if (vb.size) return "unexpected trailing VB data";
    if (!ib.U32(result.indexBuffers) || result.indexBuffers > maxBuffers) return "invalid IB count";
    for (std::uint32_t i = 0; i < result.indexBuffers; ++i)
    {
        View view{{}, 0, 2, 0};
        if (!ib.U32(view.count) || view.count > ib.size / 2 ||
            !ib.Take(std::size_t(view.count) * 2, view.bytes)) return "invalid IB payload";
        indices.push_back(view);
    }
    if (ib.size) return "unexpected trailing IB data";
    while (visuals.size)
    {
        std::uint32_t id;
        GeometryBytes visual, header, mesh;
        if (++result.found > 65536 || !visuals.Chunk(id, visual)) return "invalid visual chunk table";
        if ((id & 0x80000000u) || !visual.Find(headerId, header) || header.size != 44 ||
            header.data[0] != 4 || header.data[1] != 0 || !visual.Find(containerId, mesh))
        {
            ++result.skipped;
            continue;
        }
        std::uint32_t v, base, count, i, first, length;
        if (mesh.size != 24 || !mesh.U32(v) || !mesh.U32(base) || !mesh.U32(count) ||
            !mesh.U32(i) || !mesh.U32(first) || !mesh.U32(length)) return "invalid OGF_GCONTAINER payload";
        if (v >= vertices.size() || i >= indices.size() || !count || !length || length % 3)
            return "invalid OGF_GCONTAINER buffer or triangle count";
        const auto& src = vertices[v];
        const auto& idx = indices[i];
        if (base > src.count || count > src.count - base || first > idx.count || length > idx.count - first ||
            count > maxVertices - result.positions.size()/3 || length > maxIndices - result.indices.size())
            return "OGF_GCONTAINER range outside buffer or preview budget";
        if (src.offset == noPosition) { ++result.skipped; continue; }
        const auto start = std::uint32_t(result.positions.size()/3);
        LevelMeshData::Part part{id, std::uint32_t(result.indices.size()), length, GeometryBytes::Word(header.data + 2), {}};
        std::memcpy(part.bounds, header.data + 4, sizeof(part.bounds));
        result.parts.push_back(part);
        result.positions.resize(result.positions.size() + std::size_t(count)*3);
        for (std::uint32_t j = 0; j < count; ++j)
        {
            auto* position = result.positions.data() + std::size_t(start+j)*3;
            std::memcpy(position, src.bytes.data + std::size_t(base+j)*src.stride + src.offset, 12);
            if (!std::isfinite(position[0]) || !std::isfinite(position[1]) || !std::isfinite(position[2]))
                return "non-finite vertex position";
        }
        for (std::uint32_t j = 0; j < length; ++j)
        {
            const auto index = GeometryBytes::Word(idx.bytes.data + std::size_t(first+j)*2);
            if (index >= count) return "index outside visual vertex range";
            result.indices.push_back(start + index);
        }
    }
    output = std::move(result);
    return output.parts.empty() ? "no supported static visuals" : nullptr;
}
}
