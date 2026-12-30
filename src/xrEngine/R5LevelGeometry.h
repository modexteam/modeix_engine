#pragma once

#include "Fmesh.h"
#include "xrLevel.h"
#include <d3d9types.h>
#include <climits>
#include <cstring>
#include <memory>

namespace R5
{
struct LevelGeometry
{
    struct Part { UINT first, count; ogf_header visual; };
    xr_vector<float> positions;
    xr_vector<UINT> indices;
    xr_vector<Part> parts;

    bool Load()
    {
        struct Close { void operator()(IReader* p) const { p->close(); } };
        using Reader = std::unique_ptr<IReader, Close>;
        Reader level(FS.r_open("$level$", "level")), geometry(FS.r_open("$level$", "level.geom"));
        if (!level || !geometry) return false;
        Reader visuals(level->open_chunk(fsL_VISUALS)), vb(geometry->open_chunk(fsL_VB)), ib(geometry->open_chunk(fsL_IB));
        if (!visuals || !vb || !ib || vb->elapsed() < 4 || ib->elapsed() < 4) return false;
        struct View { const u8* data; UINT count, stride, offset; };
        xr_vector<View> vertices, triangles;
        constexpr UINT maxBuffers = 4096, maxVertices = 4000000, maxIndices = 12000000;
        static constexpr UINT sizes[] = {4,8,12,16,4,4,4,8,4,4,8,4,8,4,4,4,8};
        const UINT vc = vb->r_u32();
        if (vc > maxBuffers) return false;
        for (UINT i = 0; i < vc; ++i)
        {
            UINT stride = 0, position = UINT_MAX;
            bool end = false;
            for (UINT j = 0; j <= 64 && vb->elapsed() >= sizeof(D3DVERTEXELEMENT9); ++j)
            {
                D3DVERTEXELEMENT9 e{};
                vb->r(&e, sizeof(e));
                if (e.Stream == 0xff && e.Type == D3DDECLTYPE_UNUSED) { end = true; break; }
                if (e.Stream != 0 || e.Type >= sizeof(sizes)/sizeof(*sizes)) return false;
                const UINT next = e.Offset + sizes[e.Type];
                if (next > stride) stride = next;
                if (e.Usage == D3DDECLUSAGE_POSITION && e.UsageIndex == 0 && e.Type == D3DDECLTYPE_FLOAT3)
                    position = e.Offset;
            }
            if (!end || !stride || vb->elapsed() < 4) return false;
            const UINT count = vb->r_u32();
            if (count > UINT(vb->elapsed()) / stride) return false;
            vertices.push_back({static_cast<const u8*>(vb->pointer()), count, stride, position});
            vb->advance(count * stride);
        }
        const UINT ic = ib->r_u32();
        if (ic > maxBuffers) return false;
        for (UINT i = 0; i < ic; ++i)
        {
            if (ib->elapsed() < 4) return false;
            const UINT count = ib->r_u32();
            if (count > UINT(ib->elapsed()) / 2) return false;
            triangles.push_back({static_cast<const u8*>(ib->pointer()), count, 2, 0});
            ib->advance(count * 2);
        }
        for (UINT id = 0; id < 65536; ++id)
        {
            Reader visual(visuals->open_chunk(id));
            if (!visual) break;
            Reader header(visual->open_chunk(OGF_HEADER));
            ogf_header h{};
            if (!header || header->elapsed() != sizeof(h)) continue;
            header->r(&h, sizeof(h));
            if (h.format_version != xrOGF_FormatVersion || h.type != MT_NORMAL) continue;
            Reader mesh(visual->open_chunk(OGF_GCONTAINER));
            UINT range[6];
            if (!mesh || mesh->elapsed() != sizeof(range)) continue;
            mesh->r(range, sizeof(range));
            const auto [v, base, count, i, first, length] = range;
            if (v >= vertices.size() || i >= triangles.size() || !count || !length || length % 3) return false;
            const auto& src = vertices[v]; const auto& idx = triangles[i];
            if (src.offset == UINT_MAX) continue;
            if (base > src.count || count > src.count - base || first > idx.count || length > idx.count - first ||
                count > maxVertices - positions.size()/3 || length > maxIndices - indices.size()) return false;
            const UINT start = UINT(positions.size()/3);
            parts.push_back({UINT(indices.size()), length, h});
            positions.resize(positions.size() + size_t(count)*3);
            for (UINT j = 0; j < count; ++j)
                std::memcpy(positions.data() + size_t(start+j)*3, src.data + size_t(base+j)*src.stride + src.offset, 12);
            for (UINT j = 0; j < length; ++j)
            {
                u16 index;
                std::memcpy(&index, idx.data + size_t(first+j)*2, 2);
                if (index >= count) return false;
                indices.push_back(start + index);
            }
        }
        return !parts.empty();
    }
};
}
