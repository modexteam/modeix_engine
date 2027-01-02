#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ModeIX
{
// Only authored interiors register here, never the world's object list.
class InteriorManager
{
public:
    using Point = std::array<float, 3>;
    struct Box
    {
        // Affine world -> unit box, with local bounds [-.5, .5].
        std::array<std::array<float, 4>, 3> rows;
        Point metresPerLocalUnit;
        float boundaryDistance(const Point& point) const
        {
            float distance = 1e30f;
            for (unsigned i = 0; i != 3; ++i)
            {
                const auto& r = rows[i];
                const float local = r[0]*point[0] + r[1]*point[1] + r[2]*point[2] + r[3];
                distance = (std::min)(distance, (0.5f - std::abs(local)) * metresPerLocalUnit[i]);
            }
            return distance;
        }
    };
    struct Volume
    {
        std::uint32_t id;
        int priority;
        Box box;
    };
    static constexpr std::uint32_t Outside = UINT32_MAX;

    void remove(std::uint32_t id)
    {
        m_volumes.erase(std::remove_if(m_volumes.begin(), m_volumes.end(),
            [id](const Volume& zone) { return zone.id == id; }), m_volumes.end());
        if (m_active == id) m_active = Outside;
    }
    void add(const Volume& zone) { m_volumes.push_back(zone); }
    std::uint32_t update(const Point& point)
    {
        const Volume* best = nullptr;
        for (const auto& zone : m_volumes)
        {
            // A doorway deadband in world metres, not a fraction of room size.
            const float limit = zone.id == m_active ? -0.12f : 0.04f;
            if (zone.box.boundaryDistance(point) < limit) continue;
            if (!best || zone.priority > best->priority || (zone.priority == best->priority &&
                (zone.id == m_active || (best->id != m_active && zone.id < best->id))))
                best = &zone;
        }
        return m_active = best ? best->id : Outside;
    }
    std::uint32_t active() const { return m_active; }

private:
    std::vector<Volume> m_volumes;
    std::uint32_t m_active = Outside;
};
}
