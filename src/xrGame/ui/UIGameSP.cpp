#include "StdAfx.h"
#include "pch_script.h"
#include "UIGameSP.h"
#include "Actor.h"
#include "ParkourSettings.h"
#include "Level.h"
#include "../xrEngine/xr_input.h"

#ifdef DEBUG
#include "attachable_item.h"
#endif

#include "game_cl_single.h"
#include "ActorCondition.h"
#include "../xrEngine/XR_IOConsole.h"
#include "object_broker.h"
#include "GametaskManager.h"
#include "GameTask.h"
#include "map_manager.h"
#include "../xrEngine/FontManager.h"
#include "../xrEngine/string_table.h"
#include "../xrUI/ui_base.h"
#include "../xrUI/Widgets/UIDialogWnd.h"
#include "../xrUI/Widgets/UIStaticItem.h"

#include <algorithm>
#include <cmath>

#include "ui/UIActorMenu.h"
#include "ui/UIPdaWnd.h"
#include "ui/UIMessageBox.h"


namespace QuestMarkerOptions
{
	int mode = All;
	int size = 28;
	int opacity = 100;
	int distance = 1;
	int trace = 0;
}

namespace
{
constexpr u32 markerAccent = 0xffffca68;

void DrawMarkerText(CGameFont& font, float x, float y, u32 color, LPCSTR text)
{
	font.SetAligment(CGameFont::alCenter);
	font.SetGradient(false);
	font.SetColor(color);
	font.OutI(x, y, "%s", text);
}
}

class CQuestMarkerDialog final : public CUIDialogWnd
{
public:
	bool NeedCursor() const override { return false; }
	bool NeedCenterCursor() const override { return false; }

	bool OnKeyboardAction(int key, EUIMessages action) override
	{
		if (action != WINDOW_KEY_PRESSED)
			return false;

		using namespace QuestMarkerOptions;
		if (key == SDL_SCANCODE_J || key == SDL_SCANCODE_ESCAPE || get_binded_action(key) == kQUIT)
			HideDialog();
		else if (key == SDL_SCANCODE_UP)
			m_row = (m_row + 6) % 7;
		else if (key == SDL_SCANCODE_DOWN)
			m_row = (m_row + 1) % 7;
		else if (key == SDL_SCANCODE_LEFT || key == SDL_SCANCODE_RIGHT || key == SDL_SCANCODE_RETURN)
		{
			const int step = key == SDL_SCANCODE_LEFT ? -1 : 1;
			switch (m_row)
			{
			case 0: mode = (mode + step + ModeCount) % ModeCount; break;
			case 1: size = std::clamp(size + 4 * step, MinSize, MaxSize); break;
			case 2: opacity = std::clamp(opacity + 10 * step, MinOpacity, 100); break;
			case 3: distance = !distance; break;
			case 4: g_ledge_grab = !g_ledge_grab; break;
			case 5: g_parkour_hud = !g_parkour_hud; break;
			case 6: g_parkour_world_marker = !g_parkour_world_marker; break;
			}
		}
		return true;
	}

	void Draw() override
	{
		using namespace QuestMarkerOptions;
		const float offset = GetWndPos().y * 2.f / UI_BASE_HEIGHT;
		DrawQuad(512.f, 384.f + GetWndPos().y, 610.f, 432.f, 0xf0182028, false);
		DrawQuad(512.f, 168.f + GetWndPos().y, 610.f, 3.f, markerAccent, false);
		DrawMarker(-0.42f, -0.06f + offset, markerAccent, 125);

		auto& font = *UI().Font().pFontSystem;
		const auto title = g_pStringTable->translate("st_quest_markers_title");
		DrawMarkerText(font, 0.f, -0.36f + offset, markerAccent, title.c_str());

		const LPCSTR labels[] = {"st_quest_markers_mode", "st_quest_markers_size",
			"st_quest_markers_opacity", "st_quest_markers_distance",
			"st_modeix_parkour", "st_modeix_parkour_hud", "st_modeix_parkour_world"};
		const LPCSTR modes[] = {"st_quest_markers_off", "st_quest_markers_story", "st_quest_markers_all"};
		const auto modeText = g_pStringTable->translate(modes[mode]);
		const auto distanceText = g_pStringTable->translate(distance ? "st_quest_markers_on" : modes[Off]);
		string32 sizeText, opacityText;
		xr_sprintf(sizeText, "%d", size);
		xr_sprintf(opacityText, "%d%%", opacity);
		const auto on = g_pStringTable->translate("st_quest_markers_on");
		const auto off = g_pStringTable->translate("st_quest_markers_off");
		const LPCSTR values[] = {modeText.c_str(), sizeText, opacityText, distanceText.c_str(),
			g_ledge_grab ? on.c_str() : off.c_str(), g_parkour_hud ? on.c_str() : off.c_str(),
			g_parkour_world_marker ? on.c_str() : off.c_str()};
		for (int row = 0; row < 7; ++row)
		{
			const auto label = g_pStringTable->translate(labels[row]);
			string256 text;
			xr_sprintf(text, "%s   %s: %s", row == m_row ? ">" : " ", label.c_str(), values[row]);
			DrawMarkerText(font, 0.08f, -0.28f + offset + row * 0.09f, row == m_row ? markerAccent : 0xffffffff, text);
		}
		const auto help = g_pStringTable->translate("st_quest_markers_help");
		DrawMarkerText(font, 0.f, 0.49f + offset, 0xffc4ced8, help.c_str());
	}

	void DrawMarker(float x, float y, u32 color, int meters)
	{
		const float size = float(QuestMarkerOptions::size);
		const u32 alpha = u32(QuestMarkerOptions::opacity * 255 / 100) << 24;
		DrawQuad((x + 1.f) * UI_BASE_WIDTH * 0.5f, (y + 1.f) * UI_BASE_HEIGHT * 0.5f,
			size * UI().get_current_kx(), size, alpha | (color & 0x00ffffff), true);
		if (!QuestMarkerOptions::distance)
			return;

		string32 text;
		xr_sprintf(text, "%d m", meters);
		auto& font = *UI().Font().pFontSystem16;
		const float labelY = y + (size + 4.f) / UI_BASE_HEIGHT;
		DrawMarkerText(font, x + 0.002f, labelY + 0.003f, alpha, text);
		DrawMarkerText(font, x, labelY, alpha | 0x00ffffff, text);
	}

private:
	void DrawQuad(float x, float y, float width, float height, u32 color, bool icon)
	{
		if (!m_atlasReady)
		{
			m_atlas.CreateShader("ui\\ui_quest_markers");
			m_atlasReady = true;
		}
		m_atlas.SetTextureRect(icon ? Frect().set(0, 0, 64, 64) : Frect().set(80, 16, 112, 48));
		m_atlas.SetTextureColor(color);
		m_atlas.SetPos(x - width * 0.5f, y - height * 0.5f);
		m_atlas.SetSize(Fvector2().set(width, height));
		m_atlas.Render();
	}

	int m_row = 0;
	bool m_atlasReady = false;
	CUIStaticItem m_atlas;
};

CUIGameSP::CUIGameSP()
:m_game(nullptr), m_questMarkers(new CQuestMarkerDialog), m_game_objective(nullptr)
{
	UIChangeLevelWnd= new CChangeLevelWnd	();
}

CUIGameSP::~CUIGameSP() 
{
	delete m_questMarkers;
	delete_data(UIChangeLevelWnd);
}
 
void CUIGameSP::SetClGame (game_cl_GameState* g)
{
	inherited::SetClGame				(g);
	m_game = smart_cast<game_cl_Single*>(g);
	R_ASSERT							(m_game);
}

#ifndef MASTER_GOLD
	void attach_adjust_mode_keyb(int dik);
	void attach_draw_adjust_mode();
	void hud_adjust_mode_keyb(int dik);
	void hud_draw_adjust_mode();
#endif

void CUIGameSP::OnFrame()
{
	inherited::OnFrame();
	
	if(Device.Paused())	return;

	if(m_game_objective)
	{
		bool b_remove = false;
		int dik = get_action_dik(kSCORES, 0);
		if(dik && !pInput->iGetAsyncKeyState(dik))
			b_remove=true;
		dik = get_action_dik(kSCORES, 1);
		if(!b_remove && dik && !pInput->iGetAsyncKeyState(dik))
			b_remove=true;

		if(b_remove)
		{
			RemoveCustomStatic		("main_task");
			RemoveCustomStatic		("secondary_task");
			m_game_objective		= nullptr;
		}
	}

#ifndef MASTER_GOLD
	hud_draw_adjust_mode();
	attach_draw_adjust_mode();
#endif
}

bool CUIGameSP::IR_UIOnKeyboardPress(int dik) 
{
	if(inherited::IR_UIOnKeyboardPress(dik)) return true;
	if( Device.Paused()		) return false;

#ifndef MASTER_GOLD
	hud_adjust_mode_keyb	(dik);
	attach_adjust_mode_keyb	(dik);
#endif

	CObject* current_entity = Level().CurrentEntity();

	CInventoryOwner* pInvOwner = current_entity != nullptr ? current_entity->cast_inventory_owner() : nullptr;
	if (pInvOwner == nullptr)
	{
		return false;
	}

	CEntityAlive* EA = current_entity->cast_entity_alive();
	if (EA == nullptr || !EA->g_Alive())
	{
		return false;
	}

	CActor* pActor = pInvOwner->cast_actor();
	if (pActor == nullptr)
	{
		return false;
	}

	if (!pActor->g_Alive())
	{
		return false;
	}

	if (dik == SDL_SCANCODE_J && !TopInputReceiver())
	{
		StartDialog(m_questMarkers, true);
		return true;
	}

	switch ( get_binded_action(dik) )
	{
	case kACTIVE_JOBS:
		{
			if ( !pActor->pda_disabled() )
				ShowPdaMenu();
			break;
		}

	case kINVENTORY:
		{
			if ( !pActor->inventory_disabled() &&
                (!pActor->HudAnimator() || !pActor->HudAnimator()->StartBackpack()) )
				ShowActorMenu();

			break;
		}

	case kSCORES:
        if (!pActor->pda_disabled())
        {
            m_game_objective = AddCustomStatic("main_task", true);
            CGameTask* t1 = Level().GameTaskManager()->ActiveTask(eTaskTypeStoryline);
            CGameTask* t2 = Level().GameTaskManager()->ActiveTask(eTaskTypeAdditional);

            if (Level().GameTaskManager()->IsMultipleTask() && t1 && t2)
            {
                m_game_objective->m_static->TextItemControl()->SetTextST(t1->m_Title.c_str());
                SDrawStaticStruct* sm2 = AddCustomStatic("secondary_task", true);
                sm2->m_static->TextItemControl()->SetTextST(t2->m_Title.c_str());
            }
            else
            {
                if (t1 || t2)
                {
                    CGameTask* t = (t1) ? t1 : t2;
                    m_game_objective->m_static->TextItemControl()->SetTextST(t->m_Title.c_str());
					SDrawStaticStruct* sm2 = AddCustomStatic("secondary_task", true);
                    sm2->m_static->TextItemControl()->SetTextST(t->m_Description.c_str());
                }
                else
                {
                    m_game_objective->m_static->TextItemControl()->SetTextST("st_no_active_task");
                }
            }
        }break;
	}

	return false;
}
void CUIGameSP::Render()
{
	inherited::Render();
	const bool trace = QuestMarkerOptions::trace != 0;
	QuestMarkerOptions::trace = 0;
	if (QuestMarkerOptions::mode == QuestMarkerOptions::Off || TopInputReceiver() || Device.dwPrecacheFrame)
	{
		if (trace)
			Msg("[quest markers] disabled, dialog open or level loading (mode=%d)", QuestMarkerOptions::mode);
		return;
	}

	CObject* entity = Level().CurrentViewEntity();
	CActor* actor = entity ? entity->cast_actor() : nullptr;
	auto* tasks = Level().GameTaskManager();
	if (!actor || !actor->g_Alive() || !tasks)
	{
		if (trace)
			Msg("[quest markers] no living player camera or task manager");
		return;
	}

	// The map worker can clear a task target when its location is removed.
	struct Marker { Fvector position; u32 color; };
	Marker markers[eTaskTypeCount];
	int count = 0;
	{
		xrCriticalSectionGuard guard(Level().MapManager().UpdateCS);
		const auto add = [&](CGameTask* task, ETaskType type)
		{
			if (!task || task->GetTaskState() != eTaskStateInProgress || task->GetTaskType() != type)
				return false;
			const bool resolved = task->GetWorldMarkerPosition(markers[count].position);
			if (trace)
				Msg("[quest markers] task=%s target=%u same-level position=%d", task->GetID_script(),
					unsigned(task->GetMarkerTargetID()), int(resolved));
			if (!resolved)
				return false;
			for (int j = 0; j < count; ++j)
				if (markers[j].position.similar(markers[count].position))
					return true;
			markers[count++].color = type == eTaskTypeStoryline ? markerAccent : 0xff8addff;
			return true;
		};
		const int slots = QuestMarkerOptions::mode == QuestMarkerOptions::Story ? 1 : eTaskTypeCount;
		for (int i = 0; i < slots; ++i)
		{
			const auto type = static_cast<ETaskType>(i);
			CGameTask* tracked = tasks->ActiveTask(type);
			if (add(tracked, type))
				continue;
			// Some campaigns show quest spots without selecting a task in the PDA.
			for (const auto& entry : tasks->GetGameTasks())
			{
				CGameTask* candidate = entry.getGameTask();
				if (candidate != tracked && add(candidate, type))
					break;
			}
		}
	}

	if (trace)
		Msg("[quest markers] resolved positions=%d", count);

	for (int i = count - 1; i >= 0; --i)
	{
		Fvector position = markers[i].position;
		const float distance = actor->Position().distance_to(position);
		position.y += 0.65f;
		Fvector delta;
		delta.sub(position, Device.vCameraPosition);
		if (delta.dotproduct(Device.vCameraDirection) <= 0.05f)
		{
			if (trace)
				Msg("[quest markers] target behind camera");
			continue;
		}

		// HUD projection deliberately does not sample scene depth: walls cannot hide the icon.
		Fvector4 projected;
		Device.mFullTransform.transform(projected, position);
		if (trace)
			Msg("[quest markers] projection x=%f y=%f z=%f w=%f", projected.x, projected.y, projected.z, projected.w);
		if (!(projected.w > 0.f && projected.z >= 0.f &&
			std::abs(projected.x) <= 1.f && std::abs(projected.y) <= 1.f))
			continue;

		m_questMarkers->DrawMarker(projected.x, -projected.y, markers[i].color, iFloor(distance + 0.5f));
	}
}
