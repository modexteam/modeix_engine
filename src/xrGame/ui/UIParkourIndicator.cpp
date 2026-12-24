#include "StdAfx.h"
#include "UIParkourIndicator.h"
#include "../../xrUI/UIXmlInit.h"
#include "../../xrUI/ui_base.h"
#include "../../xrUI/ui_defs.h"
#include "../Level.h"
#include "../../xrEngine/string_table.h"
#include "../../xrEngine/FontManager.h"
#include "../../xrUI/xrUIXmlParser.h"
#include "../../xrEngine/xr_level_controller.h"
#include "../Actor.h"
#include "../ParkourSettings.h"

void CUIParkourIndicator::Init(CUIXml* xml, LPCSTR path)
{
    CUIXmlInit::InitWindow(*xml, path, 0, this);
    m_tile.CreateShader("ui\\ui_quest_markers");
    m_tile.SetTextureRect(Frect().set(80, 16, 112, 48));
    m_initialized = true;
}

void CUIParkourIndicator::Update()
{
    const auto* actor = Actor();
    const bool visible = actor && g_ledge_grab && actor->IsLedgeGrabCandidate() &&
        actor->LedgeGrabProgress() < 0.f && (g_parkour_hud || g_parkour_world_marker);
    const float step = ParkourSettings::PromptFadeSpeed() * Device.fTimeDelta;
    m_alpha = visible ? _min(1.f, m_alpha + step) : _max(0.f, m_alpha - step);
}

void CUIParkourIndicator::Draw()
{
    const auto* actor = Actor();
    if (!m_initialized || !actor || m_alpha <= 0.f)
        return;

    const auto quad = [&](float x, float y, float w, float h, u32 color)
    {
        m_tile.SetPos(x - w * .5f, y - h * .5f);
        m_tile.SetSize(Fvector2().set(w, h));
        m_tile.SetTextureColor(color);
        m_tile.Render();
    };
    const u32 alpha = u32(m_alpha * 205.f);
    const u32 bright = color_argb(alpha, 229, 233, 224);
    auto& font = *UI().Font().pFontSystem16;
    font.SetAligment(CGameFont::alCenter);
    font.SetGradient(false);
    font.SetColor(bright);
    if (g_parkour_hud)
    {
        const float x = UI_BASE_WIDTH * .5f, y = 95.f;
        for (int i = 0; i < 7; ++i)
        {
            quad(x - 7.f + float(i), y - float(i), 2.f, 3.f, bright);
            quad(x + 7.f - float(i), y - float(i), 2.f, 3.f, bright);
        }
    }

    Fvector4 point;
    Device.mFullTransform.transform(point, actor->LedgeGrabGripPoint());
    const bool onScreen = point.w > 0.f && point.z >= 0.f && _abs(point.x) < .91f && _abs(point.y) < .86f;
    const float x = (1.f + (onScreen ? point.x : 0.f)) * UI_BASE_WIDTH * .5f;
    const float y = (1.f - (onScreen ? point.y : .4f)) * UI_BASE_HEIGHT * .5f;
    EGameActions bind = kPARKOUR;
    int key = get_action_dik(bind, 0);
    if (!key) key = get_action_dik(bind, 1);
    if (!key)
    {
        key = get_action_dik(kJUMP, 0);
        if (!key) key = get_action_dik(kJUMP, 1);
    }
    const LPCSTR keyName = key == SDL_SCANCODE_SPACE ? "SPACE" : (key ? dik_to_keyname(key) : "");
    string64 keycap;
    xr_sprintf(keycap, "[%s]", keyName ? keyName : "");
    const auto out = [&](float x, float y, LPCSTR text)
    {
        font.OutI(2.f * x / UI_BASE_WIDTH - 1.f, 2.f * y / UI_BASE_HEIGHT - 1.f, "%s", text);
    };
    if (g_parkour_world_marker && onScreen)
    {
        quad(x - 52.f, y, 52.f, 22.f, color_argb(alpha / 2, 24, 28, 24));
        quad(x - 52.f, y + 11.f, 52.f, 1.f, bright);
        out(x - 52.f, y - 7.f, keycap);
        out(x + 27.f, y - 7.f, CStringTable().translate("st_modeix_climb").c_str());
    }
    const float progress = actor->LedgeGrabHoldProgress();
    if (progress > 0.f && (g_parkour_hud || g_parkour_world_marker))
    {
        const float ringY = ((g_parkour_world_marker && onScreen) ? y : 95.f) - 29.f;
        const float ringX = (g_parkour_world_marker && onScreen) ? x : UI_BASE_WIDTH * .5f;
        for (int i = 0; i < 24; ++i)
        {
            const float angle = PI_MUL_2 * float(i) / 24.f - PI_DIV_2;
            quad(ringX + cosf(angle) * 14.f * UI().get_current_kx(), ringY + sinf(angle) * 14.f,
                2.6f, 2.6f, i < progress * 24.f ? bright : color_argb(alpha / 3, 190, 192, 185));
        }
    }
}
