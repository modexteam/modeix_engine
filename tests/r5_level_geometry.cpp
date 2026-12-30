#include "../src/xrEngine/R5LevelGeometryReader.h"
#include <cassert>
#include <cstdio>

using Bytes = std::vector<std::uint8_t>;
static void word(Bytes& b, std::uint32_t n, unsigned size = 4)
{
    for (unsigned i = 0; i < size; ++i) b.push_back(std::uint8_t(n >> (8*i)));
}
static void chunk(Bytes& b, unsigned id, const Bytes& data)
{
    word(b, id); word(b, unsigned(data.size())); b.insert(b.end(), data.begin(), data.end());
}
static Bytes visual(unsigned type = 0, unsigned base = 1, unsigned first = 1, unsigned version = 4)
{
    Bytes out, header(44), range;
    header[0] = std::uint8_t(version); header[1] = std::uint8_t(type); header[2] = 17;
    chunk(out, 1, header);
    for (unsigned n : {0u, base, 3u, 0u, first, 3u}) word(range, n);
    chunk(out, 21, range);
    return out;
}
static Bytes geometry(unsigned positionOffset = 4, unsigned index = 2, bool truncate = false, unsigned usage = 0)
{
    Bytes out, vb, ib;
    word(vb, 1);
    const Bytes declaration{0,0,0,0,4,0,10,0, 0,0,std::uint8_t(positionOffset),0,2,0,std::uint8_t(usage),0,
        255,0,0,0,17,0,0,0};
    vb.insert(vb.end(), declaration.begin(), declaration.end());
    word(vb, 4);
    for (unsigned v = 0; v < 4; ++v)
    {
        word(vb, 0x12345678);
        for (float f : {float(v), float(v+4), float(v+8)})
        {
            std::uint32_t bits; std::memcpy(&bits, &f, 4); word(vb, bits);
        }
    }
    word(ib, 1); word(ib, 4);
    for (unsigned n : {1u, 0u, index, 1u}) word(ib, n, 2);
    if (truncate) ib.pop_back();
    chunk(out, 9, vb); chunk(out, 10, ib);
    return out;
}
static const char* read(const Bytes& visuals, const Bytes& geom, R5::LevelMeshData& result)
{
    Bytes level; chunk(level, 3, visuals);
    return R5::ReadLevelMesh({level.data(), level.size()}, {geom.data(), geom.size()}, result);
}
int main()
{
    R5::LevelMeshData mesh;
    Bytes visuals; chunk(visuals, 0, visual());
    assert(!read(visuals, geometry(), mesh));
    assert((mesh.positions == std::vector<float>{1,5,9, 2,6,10, 3,7,11}));
    assert((mesh.indices == std::vector<std::uint32_t>{0,2,1}));
    assert(mesh.parts[0].shader == 17 && mesh.found == 1 && mesh.vertexBuffers == 1 && mesh.indexBuffers == 1);
    std::puts("PASS simple mesh with nonzero VB/IB base and position offset");
    chunk(visuals, 19, visual(0, 0));
    assert(!read(visuals, geometry(), mesh));
    assert((mesh.positions == std::vector<float>{1,5,9, 2,6,10, 3,7,11, 0,4,8, 1,5,9, 2,6,10}));
    assert((mesh.indices == std::vector<std::uint32_t>{0,2,1, 3,5,4}));
    assert(mesh.parts[1].id == 19 && mesh.parts[1].first == 3 && mesh.parts[1].count == 3);
    std::puts("PASS sparse visual IDs and multi-mesh index rebasing");
    assert(read(visuals, {}, mesh));
    assert(mesh.parts.size() == 2);
    std::puts("PASS missing VB/IB with previous mesh preserved");
    assert(read(visuals, geometry(16), mesh));
    assert(read(visuals, geometry(4, 3), mesh));
    assert(read(visuals, geometry(4, 2, true), mesh));
    auto truncated = visuals; truncated.pop_back();
    assert(read(truncated, geometry(), mesh));
    std::puts("PASS invalid stride, local index, truncated IB payload and truncated visual chunk");
    assert(read(visuals, geometry(4, 2, false, 3), mesh));
    assert(mesh.found == 2 && mesh.skipped == 2 && mesh.parts.empty());
    for (auto bad : {visual(0, 2), visual(0, 1, 2), visual(0, 0xffffffffu)})
    {
        Bytes only; chunk(only, 0, bad);
        assert(read(only, geometry(), mesh));
    }
    std::puts("PASS VB/IB bounds, overflowing range and unsupported position declaration");
    Bytes shortHeader; chunk(shortHeader, 1, Bytes(43));
    chunk(visuals, 20, shortHeader);
    chunk(visuals, 21, visual(0, 1, 1, 3));
    chunk(visuals, 22, visual(7));
    Bytes headerOnly; Bytes header(44); header[0] = 4; chunk(headerOnly, 1, header);
    chunk(visuals, 23, headerOnly);
    assert(!read(visuals, geometry(), mesh));
    assert(mesh.found == 6 && mesh.skipped == 4 && mesh.parts.size() == 2);
    std::puts("PASS damaged header, version/type mismatch and missing container skipped");
}
