#pragma once

#include "Fmesh.h"
#include "xrLevel.h"
#include "R5LevelGeometryReader.h"
#include <memory>

namespace R5
{
struct LevelGeometry : LevelMeshData
{
    const char* Load()
    {
        static_assert(fsL_VISUALS == 3 && fsL_VB == 9 && fsL_IB == 10);
        static_assert(OGF_HEADER == 1 && OGF_GCONTAINER == 21 && MT_NORMAL == 0);
        static_assert(sizeof(ogf_header) == 44 && xrOGF_FormatVersion == 4);
        struct Close { void operator()(IReader* p) const { p->close(); } };
        using Reader = std::unique_ptr<IReader, Close>;
        const Reader level(FS.r_open("$level$", "level")), geometry(FS.r_open("$level$", "level.geom"));
        if (!level || !geometry) return "level or level.geom is missing";
        return ReadLevelMesh({static_cast<const u8*>(level->pointer()), size_t(level->elapsed())},
            {static_cast<const u8*>(geometry->pointer()), size_t(geometry->elapsed())}, *this);
    }
};
}
