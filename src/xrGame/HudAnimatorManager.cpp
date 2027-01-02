#include "StdAfx.h"
#include "HudAnimatorManager.h"
#include "player_hud.h"
#include "UIGameCustom.h"
#include "Inventory.h"
#include "Level.h"
#include "ai_space.h"
#include "../../xrScripts/script_engine.h"

CHudAnimatorManager::CHudAnimatorManager(CActor* parent)
{
	m_actor = parent;
}

CHudAnimatorManager::~CHudAnimatorManager()
{
	StopAnimator();
}

void CHudAnimatorManager::Load()
{
    // Reset contents without ending the lifetime of the collection.
    for (auto& sound : m_sounds.m_sound_items)
    {
        HUD_SOUND_ITEM::StopSound(sound);
        HUD_SOUND_ITEM::DestroySound(sound);
    }
    m_sounds.m_sound_items.clear();

	if (pSettings->line_exist(m_section, "sound_1"))
	{
		m_sounds.LoadSound(m_section.c_str(), "sound_1", "sndSnd", true);
	}

	m_fHudFov = READ_IF_EXISTS(pSettings, r_float, m_section, "hud_fov", 0.0f);
	m_fHudFovFactor = READ_IF_EXISTS(pSettings, r_float, m_section, "hud_fov_factor", 1.0f);

	m_bBlend = READ_IF_EXISTS(pSettings, r_bool, m_section, "blend", false);

	m_bCanSprint = READ_IF_EXISTS(pSettings, r_bool, m_section, "can_sprint", false);

	m_sLuaLeftCallback = READ_IF_EXISTS(pSettings, r_string, m_section, "left_lua_callback", "null");
	m_sLuaLeft2Callback = READ_IF_EXISTS(pSettings, r_string, m_section, "left2_lua_callback", "null");
	m_sLuaRightCallback = READ_IF_EXISTS(pSettings, r_string, m_section, "right_lua_callback", "null");
	m_sLuaRight2Callback = READ_IF_EXISTS(pSettings, r_string, m_section, "right2_lua_callback", "null");
	m_sLuaStartCallback = READ_IF_EXISTS(pSettings, r_string, m_section, "start_lua_callback", "null");
	m_sLuaEndCallback = READ_IF_EXISTS(pSettings, r_string, m_section, "end_lua_callback", "null");
}

bool CHudAnimatorManager::CanPlayBackpack(const shared_str& section) const
{
    if (!pSettings->section_exist(section) || !g_player_hud || !g_player_hud->GetModel()) return false;
    if (!pSettings->line_exist(section, "item_visual")) return false;
    const auto visual = pSettings->r_string(section, "item_visual");
    string_path mesh;
    if (!FS.exist(mesh, "$game_meshes$", visual) && !FS.exist(mesh, "$game_meshes$", visual, ".ogf"))
        return false;
    for (LPCSTR key : {"hands_position", "hands_orientation", "hands_position_16x9", "hands_orientation_16x9"})
        if (!pSettings->line_exist(section, key)) return false;

    for (LPCSTR alias : {"anm_show", "anm_idle", "anm_hide"})
    {
        if (!pSettings->line_exist(section, alias)) return false;
        string512 name;
        _GetItem(pSettings->r_string(section, alias), 0, name);
        const auto motion = g_player_hud->GetModel()->ID_Cycle_Safe(name);
        if (!motion.valid()) return false;
        const CMotionDef* definition = nullptr;
        if (xr_strcmp(alias, "anm_idle") != 0 && !g_player_hud->motion_length(motion, definition, 1.f))
            return false;
    }
    return true;
}

bool CHudAnimatorManager::StartBackpack()
{
    if (!IsGameTypeSingle() || IsActive() || !m_actor->HUDview() || !m_actor->g_Alive() ||
        m_actor->inventory_disabled() || !pGameGlobals || !pGameGlobals->line_exist("backpack", "backpack_animator"))
        return false;
    auto* ui = CurrentGameUI();
    if (!ui || ui->TopInputReceiver()) return false;
    if (!CanPlayBackpack(pGameGlobals->r_string("backpack", "backpack_animator"))) return false;

    m_backpack = BackpackPhase::Opening;
    m_backpackMenuOpened = false;
    m_backpackQueuedAt = Device.dwTimeGlobal;
    StartAnimator(pGameGlobals->r_string("backpack", "backpack_animator"));
    if (m_bNeedActivated) return true;
    m_backpack = BackpackPhase::None;
    return false;
}

void CHudAnimatorManager::OpenBackpackMenu()
{
    if (m_backpackMenuOpened || !m_actor->g_Alive() || Level().CurrentViewEntity() != m_actor) return;
    if (auto* ui = CurrentGameUI(); ui && !ui->TopInputReceiver())
        m_backpackMenuOpened = ui->ShowActorMenu();
}

void CHudAnimatorManager::PlayBackpackMotion(LPCSTR alias, LPCSTR sound, bool blend)
{
    m_current_motion_def = nullptr;
    const u32 duration = g_player_hud->GetAnimator()->anim_play(alias, blend, m_current_motion_def);
    m_dwMotionStartTm = m_dwMotionCurrTm = Device.dwTimeGlobal;
    m_dwMotionEndTm = m_dwMotionStartTm + duration;
    m_bStopAtEndAnimIsRunning = duration != 0;
    if (sound && m_sounds.FindSoundItem(sound, false))
        m_sounds.PlaySound(sound, m_actor->Position(), m_actor, !!m_actor->HUDview());
    if (!duration && m_backpack != BackpackPhase::Idle) OnAnimationEnd();
}

void CHudAnimatorManager::Update()
{
    if (m_backpack != BackpackPhase::None)
    {
        auto* ui = CurrentGameUI();
        if (!ui || !m_actor->g_Alive() || !m_actor->HUDview() || Level().CurrentViewEntity() != m_actor ||
            (ui->TopInputReceiver() && !ui->IsInventoryOpen()))
        {
            StopAnimator();
            return;
        }
        if (m_bNeedActivated && Device.dwTimeGlobal - m_backpackQueuedAt > 2000)
        {
            OpenBackpackMenu();
            StopAnimator();
            return;
        }
        if (m_backpack == BackpackPhase::Idle && !ui->IsInventoryOpen())
        {
            m_backpack = BackpackPhase::Closing;
            PlayBackpackMotion("anm_hide", "sndHide", true);
            return;
        }
    }
	if (m_bNeedActivated)
	{
		bool wpn_hide = !g_player_hud->attached_item(0) && !m_actor->inventory().ActiveItem() && !m_actor->inventory().GetNextActiveSlot() && !m_actor->inventory().GetActiveSlot();
		if (wpn_hide && !g_player_hud->attached_item(1))
		{
			PlayMotion();
		}
		else
		{
			CHudItem* active_item = m_actor->inventory().ActiveItem() ? m_actor->inventory().ActiveItem()->cast_hud_item() : nullptr;
			if (active_item != nullptr)
			{
				u16 slot = m_actor->inventory().GetActiveSlot();
				m_iRestoreSlot = slot;

				if (m_bForceHideItems)
				{
					m_actor->inventory().SetActiveSlot(NO_ACTIVE_SLOT);
					active_item->SwitchState(CHUDState::EHudStates::eHidden);
					active_item->SetState(CHUDState::EHudStates::eHidden);
					g_player_hud->detach_item_idx(0);
				}
				else if (active_item->GetState() != CHUDState::EHudStates::eHiding)
				{
					m_actor->inventory().Activate(NO_ACTIVE_SLOT);
				}
			}

			if (CCustomDevice* dev = m_actor->GetDevice())
			{
				m_bRestoreDetector = true;

				if (m_bForceHideItems)
				{
					dev->SwitchState(CHUDState::EHudStates::eHidden);
					dev->SetState(CHUDState::EHudStates::eHidden);
					g_player_hud->detach_item_idx(1);
				}
				else if (dev->GetState() != CHUDState::EHudStates::eHiding)
				{
					dev->HideDetector(true, true);
				}
			}
		}
	}

	UpdateAnimation();
}

void CHudAnimatorManager::StartAnimator(const shared_str& section)
{
	if (m_bNeedActivated || m_bIsPlaying)
		return;

	m_section = section;

	m_sLuaModifySect = READ_IF_EXISTS(pSettings, r_string, m_section, "modify_sect_lua_callback", "null");

	if (m_sLuaModifySect != "null")
	{
		luabind::functor<const char*> lua_func;
		if (ai().script_engine().functor(*m_sLuaModifySect, lua_func))
		{
			m_section = lua_func(m_section.c_str());
			m_sLuaModifySect = "null";
		}
		else
		{
			Msg("Error to call section modify script [%s] in animator [%s]", *m_sLuaModifySect, *m_section);
		}
	}

	m_sLuaPrecondFunc = READ_IF_EXISTS(pSettings, r_string, m_section, "precondition_functor", "null");

	if (m_sLuaPrecondFunc != "null")
	{
		luabind::functor<bool> precondition;
		if (ai().script_engine().functor(*m_sLuaPrecondFunc, precondition))
		{
			m_sLuaPrecondFunc = "null";
			if (!precondition())
			{
				return;
			}
		}
		else
		{
			Msg("Error to call precondition script [%s] in animator [%s]", *m_sLuaPrecondFunc, *m_section);
		}
	}

    if (m_backpack != BackpackPhase::None && !CanPlayBackpack(m_section)) return;
	Load();
    if (m_backpack != BackpackPhase::None)
    {
        if (pSettings->line_exist(m_section, "snd_draw")) m_sounds.LoadSound(m_section.c_str(), "snd_draw", "sndDraw", true);
        if (pSettings->line_exist(m_section, "snd_holster")) m_sounds.LoadSound(m_section.c_str(), "snd_holster", "sndHide", true);
    }
	m_bNeedActivated = true;

	if (CurrentGameUI() && CurrentGameUI()->TopInputReceiver())
	{
		CurrentGameUI()->TopInputReceiver()->HideDialog();
	}
	m_actor->set_inventory_disabled(true);
	m_actor->set_pda_disabled(true);
}

void CHudAnimatorManager::PlayMotion()
{
	g_player_hud->create_animator_item(m_section);
    if (m_backpack != BackpackPhase::None)
    {
        m_bNeedActivated = false;
        m_bIsPlaying = true;
        PlayBackpackMotion("anm_show", "sndDraw", false);
        return;
    }

	u32 ret = g_player_hud->GetAnimator()->anim_play("anm_show", m_bBlend, m_current_motion_def);

	m_bNeedActivated = false;
	m_bIsPlaying = true;

	CallStartCallback();

	if (m_sounds.FindSoundItem("sndSnd", false))
	{
		m_sounds.PlaySound("sndSnd", m_actor->Position(), m_actor, !!m_actor->HUDview(), !!(ret == 0));
	}

	if (ret > 0)
	{
		m_dwMotionStartTm = Device.dwTimeGlobal;
		m_dwMotionCurrTm = m_dwMotionStartTm;
		m_dwMotionEndTm = m_dwMotionStartTm + ret;
		m_bStopAtEndAnimIsRunning = true;
	}
	else
		m_bStopAtEndAnimIsRunning = false;
}

void CHudAnimatorManager::UpdateAnimation()
{
	if (m_current_motion_def)
	{
		if (m_bStopAtEndAnimIsRunning)
		{
			auto& marks = m_current_motion_def->marks;
			if (!marks.empty())
			{
				float motion_prev_time = ((float)m_dwMotionCurrTm - (float)m_dwMotionStartTm) / 1000.0f;
				float motion_curr_time = ((float)Device.dwTimeGlobal - (float)m_dwMotionStartTm) / 1000.0f;

				for (auto& M : marks)
				{
					if (M.is_empty())
						continue;

					auto Iprev = M.pick_mark(motion_prev_time);
					auto Icurr = M.pick_mark(motion_curr_time);
					if (Iprev == nullptr && Icurr != nullptr)
					{
						OnMotionMark(M);
					}
				}

			}

			m_dwMotionCurrTm = Device.dwTimeGlobal;
			if (m_dwMotionCurrTm > m_dwMotionEndTm)
			{
				m_current_motion_def = nullptr;
				m_dwMotionStartTm = 0;
				m_dwMotionEndTm = 0;
				m_dwMotionCurrTm = 0;
				m_bStopAtEndAnimIsRunning = false;
				OnAnimationEnd();
			}
		}
	}
}

void CHudAnimatorManager::OnMotionMark(const motion_marks& mark)
{
    if (m_backpack != BackpackPhase::None)
    {
        if (m_backpack == BackpackPhase::Opening && mark.name == "Left") OpenBackpackMenu();
        return;
    }
	if (mark.name == "Left")
	{
		CallLeftCallback();
	}
	else if (mark.name == "Left2")
	{
		CallLeft2Callback();
	}
	else if (mark.name == "Right")
	{
		CallRightCallback();
	}
	else if (mark.name == "Right2")
	{
		CallRight2Callback();
	}
}

void CHudAnimatorManager::OnAnimationEnd()
{
    if (m_backpack != BackpackPhase::None)
    {
        if (m_backpack == BackpackPhase::Opening)
        {
            OpenBackpackMenu();
            if (auto* ui = CurrentGameUI(); ui && ui->IsInventoryOpen())
            {
                m_backpack = BackpackPhase::Idle;
                PlayBackpackMotion("anm_idle", nullptr, true);
                return;
            }
        }
        else if (m_backpack == BackpackPhase::Idle)
        {
            PlayBackpackMotion("anm_idle", nullptr, true);
            return;
        }
        StopAnimator();
        return;
    }
	CallLeftCallback();
	CallLeft2Callback();
	CallRightCallback();
	CallRight2Callback();
	CallEndCallback();

	StopAnimator();

	if (m_iRestoreSlot > 0 && m_actor->inventory().ItemFromSlot(m_iRestoreSlot))
	{
		m_actor->inventory().Activate(m_iRestoreSlot);
		m_iRestoreSlot = 0;
	}

	if (m_bRestoreDetector && m_actor->GetDevice(true))
	{
		m_actor->GetDevice(true)->ToggleDetector(true);
		m_bRestoreDetector = false;
	}
}

void CHudAnimatorManager::StopAnimator()
{
    const bool wasBackpack = m_backpack != BackpackPhase::None;
    m_backpack = BackpackPhase::None;
    m_backpackMenuOpened = false;
    m_bNeedActivated = false;
    m_current_motion_def = nullptr;
    m_bStopAtEndAnimIsRunning = false;
	m_bIsPlaying = false;
	m_actor->set_inventory_disabled(false);
	m_actor->set_pda_disabled(false);
	m_sounds.StopAllSounds();
    if (g_player_hud) g_player_hud->delete_animator_item();
    if (wasBackpack)
    {
        if (g_pGameLevel && m_actor->g_Alive() && Level().CurrentViewEntity() == m_actor)
        {
            if (m_iRestoreSlot > 0 && m_actor->inventory().ItemFromSlot(m_iRestoreSlot))
                m_actor->inventory().Activate(m_iRestoreSlot);
            if (m_bRestoreDetector && m_actor->GetDevice(true)) m_actor->GetDevice(true)->ToggleDetector(true);
        }
        m_iRestoreSlot = 0;
        m_bRestoreDetector = false;
    }

	m_left_callback = nullptr;
	m_left2_callback = nullptr;
	m_right_callback = nullptr;
	m_right2_callback = nullptr;
	m_start_callback = nullptr;
	m_end_callback = nullptr;

	m_sLuaLeftCallback = "null";
	m_sLuaLeft2Callback = "null";
	m_sLuaRightCallback = "null";
	m_sLuaRight2Callback = "null";
	m_sLuaStartCallback = "null";
	m_sLuaEndCallback = "null";
	m_sLuaModifySect = "null";
}

void CHudAnimatorManager::CallLeftCallback()
{
	if (m_left_callback)
	{
		m_left_callback();
		m_left_callback = nullptr;
	}

	if (m_sLuaLeftCallback != "null")
	{
		luabind::functor<void> lua_func;
		if (ai().script_engine().functor(*m_sLuaLeftCallback, lua_func))
		{
			lua_func();
			m_sLuaLeftCallback = "null";
		}
		else
		{
			Msg("Error to call left script callback [%s] in animator [%s]", *m_sLuaLeftCallback, *m_section);
		}
	}
}

void CHudAnimatorManager::CallLeft2Callback()
{
	if (m_left2_callback)
	{
		m_left2_callback();
		m_left2_callback = nullptr;
	}

	if (m_sLuaLeft2Callback != "null")
	{
		luabind::functor<void> lua_func;
		if (ai().script_engine().functor(*m_sLuaLeft2Callback, lua_func))
		{
			lua_func();
			m_sLuaLeft2Callback = "null";
		}
		else
		{
			Msg("Error to call left2 script callback [%s] in animator [%s]", *m_sLuaLeft2Callback, *m_section);
		}
	}
}

void CHudAnimatorManager::CallRightCallback()
{
	if (m_right_callback)
	{
		m_right_callback();
		m_right_callback = nullptr;
	}

	if (m_sLuaRightCallback != "null")
	{
		luabind::functor<void> lua_func;
		if (ai().script_engine().functor(*m_sLuaRightCallback, lua_func))
		{
			lua_func();
			m_sLuaRightCallback = "null";
		}
		else
		{
			Msg("Error to call right script callback [%s] in animator [%s]", *m_sLuaRightCallback, *m_section);
		}
	}
}

void CHudAnimatorManager::CallRight2Callback()
{
	if (m_right2_callback)
	{
		m_right2_callback();
		m_right2_callback = nullptr;
	}

	if (m_sLuaRight2Callback != "null")
	{
		luabind::functor<void> lua_func;
		if (ai().script_engine().functor(*m_sLuaRight2Callback, lua_func))
		{
			lua_func();
			m_sLuaRight2Callback = "null";
		}
		else
		{
			Msg("Error to call right2 script callback [%s] in animator [%s]", *m_sLuaRight2Callback, *m_section);
		}
	}
}

void CHudAnimatorManager::CallEndCallback()
{
	if (m_end_callback)
	{
		m_end_callback();
		m_end_callback = nullptr;
	}

	if (m_sLuaEndCallback != "null")
	{
		luabind::functor<void> lua_func;
		if (ai().script_engine().functor(*m_sLuaEndCallback, lua_func))
		{
			lua_func();
			m_sLuaEndCallback = "null";
		}
		else
		{
			Msg("Error to call end script callback [%s] in animator [%s]", *m_sLuaEndCallback, *m_section);
		}
	}
}

void CHudAnimatorManager::CallStartCallback()
{
	if (m_start_callback)
	{
		m_start_callback();
		m_start_callback = nullptr;
	}

	if (m_sLuaStartCallback != "null")
	{
		luabind::functor<void> lua_func;
		if (ai().script_engine().functor(*m_sLuaStartCallback, lua_func))
		{
			lua_func();
			m_sLuaStartCallback = "null";
		}
		else
		{
			Msg("Error to call start script callback [%s] in animator [%s]", *m_sLuaStartCallback, *m_section);
		}
	}
}

ENGINE_API extern float psHUD_FOV_def;

float CHudAnimatorManager::GetHudFov() const
{
	if (!m_fHudFov || !m_bIsPlaying)
	{
		return psHUD_FOV_def * m_fHudFovFactor;
	}

	return m_fHudFov * m_fHudFovFactor;
}