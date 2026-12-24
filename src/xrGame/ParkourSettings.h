#pragma once

#include <cmath>

extern u32 g_ledge_grab;
extern bool g_parkour_hud;
extern bool g_parkour_world_marker;

namespace ParkourSettings
{
inline float Number(LPCSTR key, float fallback, float lo, float hi)
{
    float value = READ_IF_EXISTS(pSettings, r_float, "parkour", key, fallback);
    return std::isfinite(value) ? _min(_max(value, lo), hi) : fallback;
}
inline float Duration() { return Number("duration", 1.20f, 0.25f, 3.f); }
inline LPCSTR Text(LPCSTR key, LPCSTR fallback)
{
    const auto text = READ_IF_EXISTS(pSettings, r_string, "parkour", key, fallback);
    return text ? text : fallback;
}

// Hold-to-climb: how long SPACE must be held (seconds) before the climb begins.
inline float HoldDuration() { return Number("hold_duration", 0.45f, 0.15f, 1.5f); }
// HUD prompt / progress wheel tuning.
inline float PromptFadeSpeed() { return Number("prompt_fade_speed", 6.f, 1.f, 15.f); }
inline float WheelRadiusScale() { return Number("wheel_radius_scale", 1.f, 0.5f, 2.f); }
// Narrow surface support: minimum wall width (m) accepted for fence-like geometry.
inline float MinWallWidth() { return Number("min_wall_width", 0.08f, 0.02f, 0.30f); }
// Dynamic object support: also raycast dynamic objects (destroyable_object) as climb surfaces.
inline bool AllowDynamicSurfaces() { return READ_IF_EXISTS(pSettings, r_bool, "parkour", "allow_dynamic_surfaces", true); }
// Camera look-down factor during climb (0 = no tilt, 1 = full downward).
inline float CameraLookDown() { return Number("camera_look_down", 0.25f, 0.f, 1.f); }
}
