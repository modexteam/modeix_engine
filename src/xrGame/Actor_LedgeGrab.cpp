#include "StdAfx.h"
#include "Actor.h"
#include "ParkourSettings.h"
#include "ai_space.h"
#include "../xrScripts/script_engine.h"
#include "ActorEffector.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "Level.h"
#include "ui/UIGameCustom.h"
#include "../xrEngine/CameraBase.h"
#include "../xrEngine/GameMtlLib.h"
#include "../xrCore/Collision/xrXRC.h"

// Detection and cubic interpolation adapted from Demonized's Ledge Grabbing
// (MIT; see doc/licenses/demonized-ledge-grabbing.txt).
u32 g_ledge_grab = 0;
u32 g_ledge_grab_debug = 0;

namespace
{
class CIxLedgeCamera : public CAnimatorCamLerpEffectorConst
{
    float m_lookDown = 0.25f;
public:
    void SetLookDown(float v) { m_lookDown = v; }
    BOOL ProcessCam(SCamEffectorInfo& info) override
    {
        const Fvector position = info.p;
        const BOOL result = CAnimatorCamLerpEffectorConst::ProcessCam(info);
        info.p = position; // Native movement already accounts for the climb's translation.
        // Gentle downward look during climb to reveal the grip point.
        if (m_lookDown > 0.001f)
        {
            info.d.y -= m_lookDown * 0.15f;
            info.d.normalize_safe();
        }
        return result;
    }
};

bool IxLedgeReject(LPCSTR reason)
{
    if (g_ledge_grab_debug)
        Msg("* Ledge grab: %s", reason);
    return false;
}

bool IxLedgeSolidTriangle(int id)
{
    const auto& tri = Level().ObjectSpace.GetStaticTris()[id];
    return !GMLib.GetMaterialByIdx(tri.material)->Flags.test(SGameMtl::flPassable);
}

bool IxLedgeSurface(CDB::COLLIDER& query, const Fvector& from, const Fvector& direction, float length,
    float& distance, Fvector& normal, CActor* actor = nullptr)
{
    auto& space = Level().ObjectSpace;
    query.ray_query(space.GetStaticModel(), from, direction, length);
    const CDB::RESULT* nearest = nullptr;
    for (const auto& hit : query.r_vec())
        if (hit.range >= 0.f && (!nearest || hit.range < nearest->range) && IxLedgeSolidTriangle(hit.id))
            nearest = &hit;

    // Dynamic object support: also raycast dynamic collisions (destroyable_object).
    float dynDistance = distance;
    Fvector dynNormal;
    bool hasDyn = false;
    if (ParkourSettings::AllowDynamicSurfaces() && actor)
    {
        collide::rq_result dynHit;
        if (space.RayPick(from, direction, length, collide::rqtObject, dynHit, actor))
        {
            hasDyn = true;
            dynDistance = dynHit.range;
            dynNormal.set(0.f, 0.f, -1.f); // Approximate normal from ray direction
            // Use the triangle normal from the dynamic object if available.
            if (dynHit.element)
                dynNormal.invert(direction);
        }
    }

    if (!nearest && !hasDyn)
        return false;

    if (nearest && (!hasDyn || nearest->range <= dynDistance))
    {
        normal.mknormal(nearest->verts[0], nearest->verts[1], nearest->verts[2]);
        if (normal.dotproduct(direction) > 0.f)
            normal.invert();
        distance = nearest->range;
    }
    else
    {
        normal = dynNormal;
        distance = dynDistance;
    }
    return true;
}

bool IxLedgeClearance(CDB::COLLIDER& query, CActor& actor, const Fbox& actorBox, const Fvector& feet)
{
    auto& space = Level().ObjectSpace;
    Fbox body;
    body.min.add(feet, actorBox.min);
    body.max.add(feet, actorBox.max);
    // Leave a small contact tolerance for ground and the face we're touching.
    body.min.add(Fvector().set(0.045f, 0.035f, 0.045f));
    body.max.sub(Fvector().set(0.045f, 0.035f, 0.045f));
    const auto& bounds = space.GetBoundingVolume();
    // World geometry bounds aren't a ceiling. The actual overhead geometry is queried below.
    if (!bounds.contains(body.min.x, feet.y, body.min.z) ||
        !bounds.contains(body.max.x, feet.y, body.max.z))
        return false;

    Fvector center, halfSize;
    body.get_CD(center, halfSize);
    query.box_query(space.GetStaticModel(), center, halfSize);
    for (int i = 0; i < query.r_count(); ++i)
        if (IxLedgeSolidTriangle(query.r_begin()[i].id))
            return false;

    // Reject dynamic obstructions in the center and near the four corners.
    const Fvector up{0.f, 1.f, 0.f};
    for (int i = 0; i != 5; ++i)
    {
        Fvector probe{center.x, body.min.y, center.z};
        if (i != 4)
        {
            probe.x += ((i & 1) ? 0.85f : -0.85f) * halfSize.x;
            probe.z += ((i & 2) ? 0.85f : -0.85f) * halfSize.z;
        }
        collide::rq_result hit;
        if (space.RayPick(probe, up, 2.f * halfSize.y, collide::rqtDyn, hit, &actor))
            return false;
    }
    return true;
}

// Demonized's cubic Bézier interpolation, with repeated endpoints per leg
// so the curve cannot cut through the corner of the obstacle.
Fvector IxLedgeBezier(const Fvector& from, const Fvector& to, float t)
{
    clamp(t, 0.f, 1.f);
    const float u = 1.f - t;
    const float startWeight = u * u * u + 3.f * u * u * t;
    const float endWeight = 3.f * u * t * t + t * t * t;
    return {startWeight * from.x + endWeight * to.x,
            startWeight * from.y + endWeight * to.y,
            startWeight * from.z + endWeight * to.z};
}

bool IxLedgeClearSegment(CDB::COLLIDER& query, CActor& actor, const Fbox& box,
    const Fvector& from, const Fvector& to)
{
    const int steps = 1 + int(from.distance_to(to) / ParkourSettings::Number("clearance_step", 0.10f, 0.04f, 0.15f));
    for (int i = 1; i <= steps; ++i)
    {
        Fvector sample;
        sample.lerp(from, to, float(i) / float(steps));
        if (!IxLedgeClearance(query, actor, box, sample))
            return false;
    }
    return true;
}
}

bool CActor::TryStartLedgeGrab()
{
    if (m_ledgeGrabActive)
        return true;
    if (!g_ledge_grab)
        return false;
    if (!IsGameTypeSingle() || !Local() || !g_Alive() || Holder() ||
        Level().IsDemoPlay() || Level().CurrentControlEntity() != this || !HUDview() || cam_active != eacFirstEye ||
        (mstate_real & (mcClimb | mcCrouch)) || (CurrentGameUI() && CurrentGameUI()->TopInputReceiver()))
        return IxLedgeReject("actor or camera not eligible");

    auto* movement = character_physics_support()->movement();
    if (!movement->CharacterExist())
        return IxLedgeReject("physics character missing");
    if (movement->bNonInteractiveMode)
        return IxLedgeReject("physics character is non-interactive");

    const float ixLedgeMinRise = ParkourSettings::Number("min_height", 0.65f, 0.25f, 2.5f);
    const float ixLedgeMaxRise = ParkourSettings::Number("max_height", 3.10f, ixLedgeMinRise, 3.5f);
    const float ixLedgeReach = ParkourSettings::Number("reach", 1.45f, 0.3f, 2.f);
    const float ixLedgeFloorGap = ParkourSettings::Number("landing_gap", 0.06f, 0.02f, 0.12f);
    Fvector start;
    movement->GetPosition(start);
    const Fbox box = movement->Box();
    const Fvector down{0.f, -1.f, 0.f};
    const float radius = _max((box.max.x - box.min.x) * 0.5f, (box.max.z - box.min.z) * 0.5f);
    CDB::COLLIDER rayQuery;
    rayQuery.ray_options(0); // Include both windings, then ignore passable triangles.
    Fvector normal;
    const bool airborne = movement->Environment() == CPHMovementControl::peInAir || (mstate_real & mcFall);
    if (airborne)
    {
        // Contact state can temporarily read as airborne at seams and stair edges.
        // Use actual support and vertical velocity rather than discarding the input.
        Fvector velocity;
        movement->GetCharacterVelocity(velocity);
        Fvector ground = start;
        ground.y += 0.12f;
        float depth;
        if (_abs(velocity.y) > 1.25f ||
            !IxLedgeSurface(rayQuery, ground, down, 0.34f, depth, normal, this) || normal.y < 0.65f)
        {
            if (g_ledge_grab_debug)
                Msg("* Ledge grab: no nearby ground support (vertical speed %.2f m/s)", velocity.y);
            return false;
        }
    }

    Fvector facing = cam_Active()->vDirection;
    facing.y = 0.f;
    if (facing.square_magnitude() < 0.01f)
        facing.set(sin(-cam_Active()->yaw), 0.f, cos(-cam_Active()->yaw));
    facing.normalize();
    const Fvector right{facing.z, 0.f, -facing.x};
    CDB::COLLIDER boxQuery;
    boxQuery.box_options(CDB::OPT_FULL_TEST);
    bool sawObject = false;
    LPCSTR rejection = nullptr;
    for (float angle : {0.f, -0.20f, 0.20f, -0.40f, 0.40f})
    {
        Fvector forward;
        forward.mad(facing, right, angle).normalize();
        // Reach is measured from the front of the collision box, not its centre.
        const float bodyReach = _abs(forward.x) * (box.max.x - box.min.x) * 0.5f +
            _abs(forward.z) * (box.max.z - box.min.z) * 0.5f;
        const float maxDistance = ixLedgeReach + bodyReach;
        constexpr float rayBackoff = 0.10f;
        const auto face = [&](float y, float& distance, float& alignment)
        {
            Fvector origin;
            origin.mad(start, forward, -rayBackoff);
            origin.y = y;
            if (!IxLedgeSurface(rayQuery, origin, forward, maxDistance + rayBackoff, distance, normal))
                return false;
            distance -= rayBackoff;
            alignment = -normal.dotproduct(forward);
            return distance >= -0.025f && _abs(normal.y) <= 0.35f && alignment >= 0.40f;
        };
        constexpr float heights[] = {0.24f, 0.45f, 0.65f, 0.85f, 1.05f, 1.25f, 1.45f, 1.70f, 1.95f, 2.20f, 2.45f, 2.70f};
        float wallDistances[sizeof(heights) / sizeof(*heights)];
        int wallCount = 0;
        for (float height : heights)
        {
            float distance, alignment;
            if (face(start.y + height, distance, alignment))
            {
                bool duplicate = false;
                for (int i = 0; i < wallCount; ++i)
                    duplicate |= _abs(wallDistances[i] - distance) < 0.10f;
                if (!duplicate)
                    wallDistances[wallCount++] = distance;
            }
            else if (g_ledge_grab_debug && !sawObject)
            {
                Fvector origin = start;
                origin.y += height;
                collide::rq_result hit;
                sawObject = Level().ObjectSpace.RayPick(origin, forward, maxDistance, collide::rqtObject, hit, this);
            }
        }
        if (!wallCount)
            continue;
        std::sort(wallDistances, wallDistances + wallCount);
        for (int wall = 0; wall < wallCount; ++wall)
        {
            const float wallDistance = wallDistances[wall];
            if (!rejection)
                rejection = "no walkable top in height range";
            // Like the donor, scan inward above the edge; accept only a supported flat landing.
            for (int i = 0; i != 4; ++i)
            {
                Fvector probe;
                probe.mad(start, forward, wallDistance + bodyReach + 0.08f + float(i) * 0.12f);
                probe.y += ixLedgeMaxRise + 0.02f;
                float depth;
                if (!IxLedgeSurface(rayQuery, probe, down, ixLedgeMaxRise - ixLedgeMinRise + 0.02f, depth, normal, this) || normal.y < 0.866f)
                    continue;
                Fvector end = probe;
                end.y -= depth - ixLedgeFloorGap;

                // Confirm that the measured top belongs to the face ahead, not a platform behind it.
                float edgeDistance, alignment;
                if (!face(end.y - ixLedgeFloorGap - 0.10f, edgeDistance, alignment) ||
                    _abs(edgeDistance - wallDistance) > 0.35f ||
                    (wallDistance + bodyReach + 0.08f + float(i) * 0.12f - edgeDistance) * alignment < radius * 0.8f)
                {
                    rejection = "top not connected to the facing edge";
                    continue;
                }

                // Find the walkable top just behind the measured face, not at the feet destination.
                Fvector grip;
                grip.mad(start, forward, edgeDistance + 0.09f / alignment);
                grip.y = end.y + 0.17f;
                float gripDepth;
                if (!IxLedgeSurface(rayQuery, grip, down, 0.36f, gripDepth, normal, this) || normal.y < 0.866f)
                {
                    rejection = "no support immediately behind the lip";
                    continue;
                }
                grip.y -= gripDepth;

                bool supported = true;
                for (int x : {-1, 1})
                    for (int z : {-1, 1})
                    {
                        Fvector side{end.x + float(x) * radius * 0.65f, end.y + 0.12f, end.z + float(z) * radius * 0.65f};
                        float sideDepth;
                        if (!IxLedgeSurface(rayQuery, side, down, 0.31f, sideDepth, normal, this) || normal.y < 0.866f || _abs(sideDepth - 0.18f) > 0.10f)
                            supported = false;
                    }
                if (!supported)
                {
                    rejection = "landing is too narrow or uneven";
                    continue;
                }

                Fvector lift{start.x, end.y + 0.14f, start.z};
                Fvector cross{end.x, lift.y, end.z};
                if (!IxLedgeClearSegment(boxQuery, *this, box, start, lift) || !IxLedgeClearSegment(boxQuery, *this, box, lift, cross) ||
                    !IxLedgeClearSegment(boxQuery, *this, box, cross, end))
                {
                    rejection = "climb path obstructed";
                    continue;
                }

                m_ledgeGrabGrip = grip;
                m_ledgeGrabPath[0] = start;
                m_ledgeGrabPath[1] = lift;
                m_ledgeGrabPath[2] = cross;
                m_ledgeGrabPath[3] = end;
                m_ledgeGrabBox = box;
                m_ledgeGrabElapsed = 0.f;
                m_ledgeGrabDuration = ParkourSettings::Duration() +
                    _max(0.f, end.y - start.y - 1.f) * ParkourSettings::Number("duration_per_meter", 0.18f, 0.f, 0.6f);
                m_ledgeGrabSoundPlayed = false;
                m_ledgeGrabSoundAt = ParkourSettings::Number("sound_fraction", 26.f / 86.f, 0.f, 1.f);
                m_ledgeGrabActive = true;
                if (g_ledge_grab_debug)
                    Msg("* Ledge grab: caught edge, rise %.2f m, face distance %.2f m", end.y - start.y - ixLedgeFloorGap, edgeDistance);
                const auto ixLedgeCamera = ParkourSettings::Text("camera_motion", "");
                if (*ixLedgeCamera && HasCameraEffector() && FS.exist("$game_anims$", ixLedgeCamera))
                {
                    auto* effect = new CIxLedgeCamera();
                    effect->SetType(eCELedgeGrab);
                    effect->SetCyclic(false);
                    effect->SetFactor(ParkourSettings::Number("camera_strength", 0.30f, 0.f, 1.f));
                    effect->SetLookDown(ParkourSettings::CameraLookDown());
                    effect->Start(ixLedgeCamera);
                    Cameras().AddCamEffector(effect);
                    if (g_ledge_grab_debug)
                        Msg("* Ledge grab: camera animation started: %s", ixLedgeCamera);

                }
                StopAnyMove();
                movement->SetVelocity(Fvector().set(0.f, 0.f, 0.f));
                return true;
            }
        }
    }
    if (sawObject && !rejection)
        return IxLedgeReject("hit an object collision form, not a static level wall");
    return IxLedgeReject(rejection ? rejection : "no solid wall within configured reach");
}

float CActor::LedgeGrabProgress() const
{
    return m_ledgeGrabActive ? m_ledgeGrabElapsed / m_ledgeGrabDuration : -1.f;
}

void CActor::CancelLedgeGrab()
{
    if (m_ledgeGrabActive && HasCameraEffector())
        Cameras().RemoveCamEffector(eCELedgeGrab);
    m_ledgeGrabActive = false;
}

bool CActor::UpdateLedgeGrab(float dt)
{
    if (!m_ledgeGrabActive)
        return false;

    auto* movement = character_physics_support()->movement();
    if (!g_ledge_grab || !g_Alive() || Holder() || !HUDview() || cam_active != eacFirstEye ||
        movement->bNonInteractiveMode || !movement->CharacterExist() || (CurrentGameUI() && CurrentGameUI()->TopInputReceiver()))
    {
        CancelLedgeGrab();
        return IxLedgeReject("climb interrupted: actor, camera or UI state changed");
    }

    const auto sample = [this](float t)
    {
        if (t < 0.53f)
            return IxLedgeBezier(m_ledgeGrabPath[0], m_ledgeGrabPath[1], t / 0.53f);
        if (t < 0.90f)
            return IxLedgeBezier(m_ledgeGrabPath[1], m_ledgeGrabPath[2], (t - 0.53f) / 0.37f);
        return IxLedgeBezier(m_ledgeGrabPath[2], m_ledgeGrabPath[3], (t - 0.90f) / 0.10f);
    };
    const float t = _min(m_ledgeGrabElapsed / m_ledgeGrabDuration, 1.f);
    const Fvector current = sample(t);
    const float elapsed = _min(m_ledgeGrabElapsed + _min(dt, 0.035f), m_ledgeGrabDuration);
    const float nextT = _min(elapsed / m_ledgeGrabDuration, 1.f);
    const Fvector next = sample(nextT);
    Fvector physical;
    movement->GetPosition(physical);
    CDB::COLLIDER query;
    query.box_options(CDB::OPT_FULL_TEST);
    if (physical.distance_to_sqr(current) > 0.12f * 0.12f)
    {
        if (g_ledge_grab_debug)
            Msg("* Ledge grab: climb interrupted: physics displaced the actor by %.3f m (progress %.2f)", physical.distance_to(current), t);
        CancelLedgeGrab();
        return false;
    }
    if (!IxLedgeClearSegment(query, *this, m_ledgeGrabBox, physical, next))
    {
        CancelLedgeGrab();
        return IxLedgeReject("climb interrupted: path obstructed during motion");
    }
    StopAnyMove();
    movement->SetVelocity(Fvector().set(0.f, 0.f, 0.f));
    movement->SetPosition(next);
    Position().set(next);
    m_ledgeGrabElapsed = elapsed;
    if (!m_ledgeGrabSoundPlayed && nextT >= m_ledgeGrabSoundAt)
    {
        m_ledgeGrabSoundPlayed = true;
        luabind::functor<void> sound;
        if (ai().script_engine().functor("modeix_parkour.play_grunt", sound))
            sound();
    }
    if (nextT >= 1.f)
    {
        CancelLedgeGrab();
        if (g_ledge_grab_debug)
            Msg("* Ledge grab: landed");
    }
    return true;
}

// ------------------------------------------------------------------
// Probe whether a climb is possible (used for HUD parkour indicator).
// Runs the same detection as TryStartLedgeGrab but does not start the climb.
bool CActor::ProbeLedgeGrab()
{
    if (m_ledgeGrabActive)
        return true;
    if (!g_ledge_grab)
        return false;
    if (!IsGameTypeSingle() || !Local() || !g_Alive() || Holder() ||
        Level().IsDemoPlay() || Level().CurrentControlEntity() != this || !HUDview() || cam_active != eacFirstEye ||
        (mstate_real & (mcClimb | mcCrouch)) || (CurrentGameUI() && CurrentGameUI()->TopInputReceiver()))
        return false;

    auto* movement = character_physics_support()->movement();
    if (!movement->CharacterExist() || movement->bNonInteractiveMode)
        return false;

    const float ixLedgeMinRise = ParkourSettings::Number("min_height", 0.65f, 0.25f, 2.5f);
    const float ixLedgeMaxRise = ParkourSettings::Number("max_height", 3.10f, ixLedgeMinRise, 3.5f);
    const float ixLedgeReach = ParkourSettings::Number("reach", 1.45f, 0.3f, 2.f);
    const float ixLedgeFloorGap = ParkourSettings::Number("landing_gap", 0.06f, 0.02f, 0.12f);
    Fvector start;
    movement->GetPosition(start);
    const Fbox box = movement->Box();
    const float radius = _max((box.max.x - box.min.x) * 0.5f, (box.max.z - box.min.z) * 0.5f);
    CDB::COLLIDER rayQuery;
    rayQuery.ray_options(0);
    Fvector normal;

    Fvector facing = cam_Active()->vDirection;
    facing.y = 0.f;
    if (facing.square_magnitude() < 0.01f)
        facing.set(sin(-cam_Active()->yaw), 0.f, cos(-cam_Active()->yaw));
    facing.normalize();
    const Fvector right{facing.z, 0.f, -facing.x};

    for (float angle : {0.f, -0.20f, 0.20f, -0.40f, 0.40f})
    {
        Fvector forward;
        forward.mad(facing, right, angle).normalize();
        const float bodyReach = _abs(forward.x) * (box.max.x - box.min.x) * 0.5f +
            _abs(forward.z) * (box.max.z - box.min.z) * 0.5f;
        const float maxDistance = ixLedgeReach + bodyReach;
        constexpr float rayBackoff = 0.10f;
        const auto face = [&, this](float y, float& distance, float& alignment)
        {
            Fvector origin;
            origin.mad(start, forward, -rayBackoff);
            origin.y = y;
            if (!IxLedgeSurface(rayQuery, origin, forward, maxDistance + rayBackoff, distance, normal, this))
                return false;
            distance -= rayBackoff;
            alignment = -normal.dotproduct(forward);
            return distance >= -0.025f && _abs(normal.y) <= 0.35f && alignment >= 0.40f;
        };
        constexpr float heights[] = {0.24f, 0.45f, 0.65f, 0.85f, 1.05f, 1.25f, 1.45f, 1.70f, 1.95f, 2.20f, 2.45f, 2.70f};
        for (float height : heights)
        {
            float distance, alignment;
            if (!face(start.y + height, distance, alignment))
                continue;
            // Quick landing check
            for (int i = 0; i != 4; ++i)
            {
                Fvector probe;
                probe.mad(start, forward, distance + bodyReach + 0.08f + float(i) * 0.12f);
                probe.y += ixLedgeMaxRise + 0.02f;
                float depth;
                if (!IxLedgeSurface(rayQuery, probe, Fvector{0.f, -1.f, 0.f}, ixLedgeMaxRise - ixLedgeMinRise + 0.02f, depth, normal) || normal.y < 0.866f)
                    continue;
                return true; // Found a valid ledge
            }
        }
    }
    return false;
}

float CActor::LedgeGrabHoldProgress() const
{
    if (!m_ledgeGrabCandidate || m_ledgeGrabHoldRequired <= 0.f)
        return -1.f;
    return _min(m_ledgeGrabHoldTime / m_ledgeGrabHoldRequired, 1.f);
}
