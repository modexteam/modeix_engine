#include "stdafx.h"
#include "UIPdaWnd.h"
#include "../../xrEngine/xr_input.h"
#include "../../xrEngine/xr_level_controller.h"
#include "UICharacterInfo.h"
#include "../inventory_item.h"
#include "../../xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "../../xrEngine/Render.h"
#include "../../xrUI/ui_base.h"
#include "../../xrUI/Widgets/UI3tButton.h"
#include "../Actor.h"
#include "../Inventory.h"
#include "../alife_simulator.h"
#include "../alife_object_registry.h"
#include "../../xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "../../xrUI/Widgets/UIListBox.h"
#include "../../xrUI/Widgets/UIListBoxItem.h"
#include "../../xrUI/Widgets/UIListWnd.h"
#include "../../xrUI/Widgets/UITreeViewItem.h"
#include "../PDA.h"
#include "../encyclopedia_article.h"
#include "../../xrEngine/string_table.h"
#include "../../Include/xrRender/UIShader.h"

#include "../../xrUI/xrUIXmlParser.h"
#include "../../xrUI/UIXmlInit.h"
#include "../../xrUI/ui_defs.h"
#include "../../xrUI/UICursor.h"
#include "UIInventoryUtilities.h"

#include "../Level.h"
#include "UIGameCustom.h"

#include "../../xrUI/Widgets/UIStatic.h"
#include "../../xrUI/Widgets/UIFrameWindow.h"
#include "../../xrUI/Widgets/UITabControl.h"
#include "UIMapWnd.h"
#include "../../xrUI/Widgets/UIFrameLineWnd.h"
#include "object_broker.h"
#include "UIMessagesWindow.h"
#include "UIMainIngameWnd.h"
#include "../../xrUI/Widgets/UITabButton.h"
#include "../../xrUI/Widgets/UIAnimatedStatic.h"

#include "../../xrUI/UIHelper.h"
#include "../../xrUI/Widgets/UIHint.h"
#include "../../xrUI/Widgets/UIBtnHint.h"
#include "UITaskWnd.h"
#include "UIRankingWnd.h"
#include "UILogsWnd.h"
#include "UIFactionWarWnd.h"
#include "UIScriptWnd.h"
#include "UIPdaContactsWnd.h"
#include <algorithm>

#define PDA_XML		"pda.xml"

u32 g_pda_info_state = 0;

void RearrangeTabButtons(CUITabControl* pTab);

namespace
{
constexpr LPCSTR researchAtlas = "ui\\ui_pda_research";
constexpr int researchCards = 6;

CUIListBox* CreatePdaList(CUIXml& xml, LPCSTR path, CUIWindow* parent, CUIWindow* listener)
{
	auto* list = new CUIListBox();
	list->SetAutoDelete(true);
	parent->AttachChild(list);
	CUIXmlInit::InitListBox(xml, path, 0, list);
	list->SetMessageTarget(listener);
	list->SetImmediateSelection(false);
	return list;
}

void ShowPdaText(CUIScrollView& view, LPCSTR text)
{
	view.Clear();
	if (text && *text)
	{
		auto* line = new CUITextWnd();
		line->SetWidth(view.GetDesiredChildWidth());
		line->TextItemControl().SetTextComplexMode(true);
		line->SetText(text);
		line->AdjustHeightToText();
		view.AddWindow(line, true);
	}
	view.ScrollToBegin();
}

class CResearchTile final : public CUIStatic
{
public:
	bool OnMouseDown(int button) override
	{
		if (button != MOUSE_1)
			return false;
		GetMessageTarget()->SendMessage(this, BUTTON_CLICKED);
		return true;
	}
};

void SetResearchTexture(CUIStatic& item, const Frect& rect)
{
	item.InitTexture(researchAtlas);
	item.GetUIStaticItem().SetTextureRect(rect);
	item.SetStretchTexture(true);
}
}

class CUIPdaResearch final : public CUIWindow
{
public:
	void Init()
	{
		CUIXml xml;
		xml.Load(CONFIG_PATH, UI_PATH, "pda_research.xml");
		CUIXmlInit::InitWindow(xml, "root", 0, this);
		m_header = UIHelper::CreateStatic(xml, "header", this);
		m_detail = UIHelper::CreateStatic(xml, "detail", this);
		UIHelper::CreateStatic(xml, "help", this);
		const Frect solid = Frect().set(144, 80, 176, 112);
		for (int i = 0; i < researchCards; ++i)
		{
			auto* tile = new CResearchTile();
			m_tiles[i] = tile;
			tile->SetAutoDelete(true);
			AttachChild(tile);
			tile->SetMessageTarget(this);
			CUIXmlInit::InitStatic(xml, "card", 0, tile);
			tile->SetWndPos(Fvector2().set(12.f + (i % 3) * 294.f, 76.f + (i / 3) * 153.f));
			SetResearchTexture(*tile, solid);

			auto* icon = new CUIStatic();
			m_icons[i] = icon;
			icon->SetAutoDelete(true);
			tile->AttachChild(icon);
			icon->SetWndPos(Fvector2().set(112.f, 14.f));
			icon->SetWndSize(Fvector2().set(52.f, 52.f));
			const float x = float(i % 4) * 64.f;
			const float y = float(i / 4) * 64.f;
			SetResearchTexture(*icon, Frect().set(x, y, x + 64.f, y + 64.f));
		}
	}

	void Show(bool status) override
	{
		CUIWindow::Show(status);
		if (status)
			Refresh();
	}

	void Update() override
	{
		CUIWindow::Update();
		if (Device.dwTimeGlobal - m_lastUpdate >= 1000)
			Refresh();
	}

	void SendMessage(CUIWindow* sender, s16 message, void* data) override
	{
		if (message == BUTTON_CLICKED)
			for (int i = 0; i < m_count; ++i)
				if (sender == m_tiles[i])
				{
					m_row = i;
					Refresh();
					return;
				}
		CUIWindow::SendMessage(sender, message, data);
	}

	bool OnKeyboardAction(int key, EUIMessages action) override
	{
		if (action != WINDOW_KEY_PRESSED)
			return false;
		int purchase = 0;
		switch (key)
		{
		case SDL_SCANCODE_LEFT: m_page = (m_page + 2) % 4 + 1; m_row = 0; break;
		case SDL_SCANCODE_RIGHT: m_page = m_page % 4 + 1; m_row = 0; break;
		case SDL_SCANCODE_UP: if (m_count) m_row = (m_row + m_count - 1) % m_count; break;
		case SDL_SCANCODE_DOWN: if (m_count) m_row = (m_row + 1) % m_count; break;
		case SDL_SCANCODE_RETURN: purchase = 1; break;
		case SDL_SCANCODE_SPACE: purchase = 2; break;
		default: return false;
		}
		Refresh(purchase);
		return true;
	}

private:
	void Refresh(int action = 0)
	{
		m_lastUpdate = Device.dwTimeGlobal;
		auto& scripts = ai().script_engine();
		luabind::functor<int> count;
		luabind::functor<LPCSTR> header, card, detail, screen;
		if (!scripts.functor("pda_progression.research_count", count) ||
			!scripts.functor("pda_progression.research_header", header) ||
			!scripts.functor("pda_progression.research_card", card) ||
			!scripts.functor("pda_progression.research_detail", detail))
		{
			m_header->SetTextST("st_pr_unavailable");
			return;
		}
		const int visibleCards = count(m_page);
		m_count = std::clamp(visibleCards, 0, researchCards);
		if (m_row >= m_count)
			m_row = 0;
		if (action && m_count && scripts.functor("pda_progression.screen", screen))
			screen(m_page, m_row, action);
		m_header->SetText(header(m_page));
		m_detail->SetText(detail(m_page, m_row));
		for (int i = 0; i < researchCards; ++i)
		{
			m_tiles[i]->Show(i < m_count);
			if (i >= m_count)
				continue;
			m_tiles[i]->SetText(card(m_page, i + 1));
			m_tiles[i]->SetTextureColor(i == m_row ? 0xff255b63 : 0xf01a2833);
			m_icons[i]->SetTextureColor(i == m_row ? 0xffb0f3e4 : 0xff77a1b2);
		}
	}

	CUIStatic* m_header = nullptr;
	CUIStatic* m_detail = nullptr;
	CResearchTile* m_tiles[researchCards] = {};
	CUIStatic* m_icons[researchCards] = {};
	int m_page = 1;
	int m_row = 0;
	int m_count = 0;
	u32 m_lastUpdate = 0;
};

CUIPdaWnd::CUIPdaWnd()
{
	LoadCallbackGlobals(m_isSetActiveSubdialog, m_onSetActiveSubdialog, "OnSetActiveSubdialog");

	pUITaskWnd       = nullptr;
	pUIFactionWarWnd = nullptr;
	pUIRankingWnd    = nullptr;
	pUILogsWnd       = nullptr;
	UIPdaContactsWnd = nullptr;
	m_hint_wnd       = nullptr;

	LoadCallbackGlobals(m_isSetActiveSubdialog, m_onSetActiveSubdialog, "OnSetActiveSubdialog");
	Init();
}

CUIPdaWnd::~CUIPdaWnd()
{
	CloseStalkerProfile();
	if (m_progressionView && UIMainPdaFrame->IsChild(m_progressionView))
		UIMainPdaFrame->DetachChild(m_progressionView);
	delete_data(m_progressionView);
	if (m_ranksView && UIMainPdaFrame->IsChild(m_ranksView))
		UIMainPdaFrame->DetachChild(m_ranksView);
	delete_data(m_ranksView);
	if (m_researchView && UIMainPdaFrame->IsChild(m_researchView))
		UIMainPdaFrame->DetachChild(m_researchView);
	delete_data(m_researchView);
	delete_data( pUITaskWnd );
	delete_data( pUIFactionWarWnd );
	delete_data( UIPdaContactsWnd );
	delete_data( pUIRankingWnd );
	delete_data( pUILogsWnd );
	delete_data( m_hint_wnd );
	delete_data( UINoice );
	delete_data(m_pdaScreenBackground);
}

void CUIPdaWnd::Init()
{
	CUIXml					uiXml;
	uiXml.Load				(CONFIG_PATH, UI_PATH, PDA_XML);

	m_pActiveDialog			= nullptr;
	m_sActiveSection		= "";

	CUIXmlInit::InitWindow	(uiXml, "main", 0, this);

	const bool studioShell = uiXml.NavigateToNode("studio_shell", 0) != nullptr;
	if (studioShell)
		UIHelper::CreateStatic(uiXml, "studio_shell", this)->Enable(false);
	UIMainPdaFrame			= UIHelper::CreateStatic	( uiXml, "background_static", this );
	if (!studioShell && FS.exist("$game_textures$", "pda\\pda_screen.dds"))
	{
		// This static is drawn only in the screen RT, never on the 2D menu.
		m_pdaScreenBackground = new CUIStatic();
		m_pdaScreenBackground->SetWndSize(Fvector2().set(UI_BASE_WIDTH, UI_BASE_HEIGHT));
		m_pdaScreenBackground->SetWndPos(Fvector2().set(0.f, 0.f));
		if (m_pdaScreenBackground->InitTexture("pda\\pda_screen", false))
			m_pdaScreenBackground->SetStretchTexture(true);
		else
			xr_delete(m_pdaScreenBackground);
	}
	m_caption				= UIHelper::CreateStatic	( uiXml, "caption_static", this );
	m_caption_const			= ( m_caption->TextItemControl()->GetText() );
	if (uiXml.NavigateToNode("clock_wnd"))
	m_clock					= UIHelper::CreateTextWnd	( uiXml, "clock_wnd", this );

	if (uiXml.NavigateToNode("anim_static"))
	{
		m_anim_static = new CUIAnimatedStatic();
		AttachChild(m_anim_static);
		m_anim_static->SetAutoDelete(true);
		CUIXmlInit::InitAnimatedStatic(uiXml, "anim_static", 0, m_anim_static);
	}
	m_btn_close				= UIHelper::Create3tButton( uiXml, "close_button", this );
	m_hint_wnd				= UIHelper::CreateHint( uiXml, "hint_wnd" );

	UITabControl					= new CUITabControl();
	UITabControl->SetAutoDelete		(true);
	AttachChild						(UITabControl);
	CUIXmlInit::InitTabControl		(uiXml, "tab", 0, UITabControl);
	UITabControl->SetMessageTarget	(this);
	if (UITabControl->GetButtonById("eptResearch"))
	{
		m_researchView = new CUIPdaResearch();
		m_researchView->Init();
	}
	if (UITabControl->GetButtonById("eptEncyclopedia"))
	{
		CUIXml progressionXml;
		progressionXml.Load(CONFIG_PATH, UI_PATH, "pda_progression.xml");
		m_progressionView = new CUIWindow();
		CUIXmlInit::InitWindow(progressionXml, "root", 0, m_progressionView);
		UIHelper::CreateFrameWindow(progressionXml, "index_frame", m_progressionView);
		UIHelper::CreateFrameWindow(progressionXml, "reader_frame", m_progressionView);
		UIHelper::CreateStatic(progressionXml, "index_header", m_progressionView);
		m_articleTitle = UIHelper::CreateStatic(progressionXml, "reader_header", m_progressionView);
		m_articleTitle->SetEllipsis(1, 0);
		m_articleList = new CUIListWnd();
		m_articleList->SetAutoDelete(true);
		m_progressionView->AttachChild(m_articleList);
		CUIXmlInit::InitListWnd(progressionXml, "articles", 0, m_articleList);
		m_articleList->SetMessageTarget(this);
		m_articleList->EnableScrollBar(true);
		CUIXmlInit::InitFont(progressionXml, "group_font", 0, m_articleGroupColor, m_articleGroupFont);
		CUIXmlInit::InitFont(progressionXml, "article_font", 0, m_articleItemColor, m_articleItemFont);
		m_articleDetail = new CUIScrollView();
		m_articleDetail->SetAutoDelete(true);
		m_progressionView->AttachChild(m_articleDetail);
		CUIXmlInit::InitScrollView(progressionXml, "reader", 0, m_articleDetail);
	}
	if (UITabControl->GetButtonById("eptProgression"))
	{
		CUIXml ranksXml;
		ranksXml.Load(CONFIG_PATH, UI_PATH, "pda_ranks.xml");
		m_ranksView = new CUIWindow();
		CUIXmlInit::InitWindow(ranksXml, "root", 0, m_ranksView);
		UIHelper::CreateFrameWindow(ranksXml, "rank_frame", m_ranksView);
		UIHelper::CreateFrameWindow(ranksXml, "bio_frame", m_ranksView);
		for (LPCSTR node : {"rank_header", "bio_header", "column_place", "column_name", "column_rank"})
			UIHelper::CreateStatic(ranksXml, node, m_ranksView);
		m_rankList = CreatePdaList(ranksXml, "stalkers", m_ranksView, this);
		m_rankProfile = new CUICharacterInfo();
		m_rankProfile->SetAutoDelete(true);
		m_ranksView->AttachChild(m_rankProfile);
		m_rankProfile->InitCharacterInfo(&ranksXml, "character_info");
		m_profileButton = UIHelper::Create3tButton(ranksXml, "character_info:profile_button", m_rankProfile);
		m_profileButton->SetMessageTarget(this);
		m_rankProfile->Show(true);
		m_profileButton->TextItemControl()->SetTextST("st_profile");
		m_profileButton->Show(false);
		m_stalkerProfile = new CUIWindow();
		m_stalkerProfile->SetAutoDelete(true);
		UIMainPdaFrame->AttachChild(m_stalkerProfile);
		CUIXmlInit::InitWindow(ranksXml, "root", 0, m_stalkerProfile);
		UIHelper::CreateFrameWindow(ranksXml, "rank_frame", m_stalkerProfile);
		UIHelper::CreateFrameWindow(ranksXml, "bio_frame", m_stalkerProfile);
		m_profileViewport = UIHelper::CreateStatic(ranksXml, "profile_viewport", m_stalkerProfile);
		m_profileViewport->TextureOff();
		m_profileUnavailable = UIHelper::CreateStatic(ranksXml, "profile_unavailable", m_stalkerProfile);
		m_profileLock = UIHelper::CreateStatic(ranksXml, "profile_lock", m_stalkerProfile);
		m_profileWeapons = new CUIScrollView();
		m_profileWeapons->SetAutoDelete(true);
		m_stalkerProfile->AttachChild(m_profileWeapons);
		CUIXmlInit::InitScrollView(ranksXml, "profile_weapons", 0, m_profileWeapons);
		m_stalkerDossier = new CUICharacterInfo();
		m_stalkerDossier->SetAutoDelete(true);
		m_stalkerProfile->AttachChild(m_stalkerDossier);
		m_stalkerDossier->InitCharacterInfo(&ranksXml, "character_info");
		UIHelper::CreateStatic(ranksXml, "profile_separator", m_stalkerProfile);
		m_profileBack = UIHelper::Create3tButton(ranksXml, "profile_back", m_stalkerProfile);
		m_profileBack->SetMessageTarget(this);
		m_stalkerProfile->Show(false);
	}

	pUITaskWnd					= new CUITaskWnd();
	pUITaskWnd->hint_wnd		= m_hint_wnd;
	pUITaskWnd->Init			();

	if (UITabControl->GetButtonById("eptFractionWar"))
	{
		pUIFactionWarWnd = new CUIFactionWarWnd();
		pUIFactionWarWnd->hint_wnd = m_hint_wnd;
		pUIFactionWarWnd->Init();
	}

	if (UITabControl->GetButtonById("eptContacts"))
	{
		UIPdaContactsWnd = new CUIPdaContactsWnd();
		UIPdaContactsWnd->Init();
	}
	pUIRankingWnd					= new CUIRankingWnd();
	pUIRankingWnd->Init				();

	pUILogsWnd						= new CUILogsWnd();
	pUILogsWnd->Init				();


	UINoice					= new CUIStatic();
	UINoice->SetAutoDelete	( true );
	CUIXmlInit::InitStatic	( uiXml, "noice_static", 0, UINoice );

	const static bool rearrangeButtons = EngineExternal()[EEngineExternalUI::PdaRearrangeTabButtons];
	if (uiXml.ReadAttribInt("tab", 0, "auto_rearrange",
		rearrangeButtons && !m_researchView && !m_ranksView && !m_progressionView ? 1 : 0))
		RearrangeTabButtons		(UITabControl);
}

void CUIPdaWnd::SendMessage(CUIWindow* pWnd, s16 msg, void* pData)
{
	if (msg == BUTTON_CLICKED && pWnd && pWnd == m_profileButton)
	{
		OpenStalkerProfile();
		return;
	}
	if (msg == BUTTON_CLICKED && pWnd && pWnd == m_profileBack)
	{
		CloseStalkerProfile();
		return;
	}
	if (msg == LIST_ITEM_SELECT && pWnd == m_rankList)
	{
		ShowRankSelection();
		return;
	}
	if (msg == LIST_ITEM_CLICKED && pWnd == m_articleList)
	{
		auto* item = static_cast<CUITreeViewItem*>(pData);
		if (item && !item->IsRoot())
		{
			m_progressionRow = item->GetValue();
			ShowArticle();
		}
		else if (item)
		{
			m_articleTitle->SetTextST("st_pr_encyclopedia");
			ShowPdaText(*m_articleDetail, nullptr);
		}
		return;
	}
	switch ( msg )
	{
	case TAB_CHANGED:
		{
			if ( pWnd == UITabControl )
			{
				SetActiveSubdialog			(UITabControl->GetActiveId());
			}
			break;
		}
	case BUTTON_CLICKED:
		{
			if ( pWnd == m_btn_close )
			{
				HideDialog();
			}
			break;
		}
	default:
		{
		if (m_pActiveDialog)
			m_pActiveDialog->SendMessage	(pWnd, msg, pData);
		}
	};
}

void CUIPdaWnd::Show(bool status)
{
	inherited::Show						(status);
	if(status)
	{
		InventoryUtilities::SendInfoToActor	("ui_pda");
		// Equip on the main game frame, after the dialog holder finishes opening.
		auto* actor = Actor();
		auto* pda = actor ? actor->GetPDA() : nullptr;
		m_pdaEquipPending = pda && actor->g_Alive() && actor->HUDview() && pda->CanEquipPdaScreen();
		m_pdaHeldMode = m_pdaEquipPending;
		m_pdaFocused = false;
		m_pdaClickDown = false;
		if (m_pdaHeldMode)
		{
			GetUICursor().Hide();
			actor->StopAnyMove(); // Clear movement held before opening the PDA.
		}
		m_pdaScreenReported = false;
		m_pdaEquipStarted = m_pdaEquipNextTry = Device.dwTimeGlobal;

		if (m_sActiveSection == nullptr || strcmp(m_sActiveSection.c_str(), "") == 0)
		{
			SetActiveSubdialog				("eptTasks");
			UITabControl->SetActiveTab		("eptTasks");
		}
		else
			SetActiveSubdialog(m_sActiveSection);
	}else
	{
		CloseStalkerProfile();
		m_pdaEquipPending = false;
		SetRenderOnHud(false);
		m_pdaReleasePending = m_pdaRequestedSlot;
		ResetPdaInputMode(false);
		InventoryUtilities::SendInfoToActor	("ui_pda_hide");
		CurrentGameUI()->UIMainIngameWnd->SetFlashIconState_(CUIMainIngameWnd::efiPdaTask, false);
		if (m_pActiveDialog)
		{
			m_pActiveDialog->Show				(false);
			if (UIMainPdaFrame->IsChild(m_pActiveDialog))
				UIMainPdaFrame->DetachChild(m_pActiveDialog);
			m_pActiveDialog = pUITaskWnd; //hack for script window
		}
		g_btnHint->Discard					();
		g_statHint->Discard					();
	}
}

void CUIPdaWnd::ResetPdaInputMode(bool showFallbackCursor)
{
	m_pdaHeldMode = false;
	m_pdaFocused = false;
	m_pdaClickDown = false;
	if (showFallbackCursor && GetHolder() && GetHolder()->TopInputReceiver() == this)
		GetUICursor().Show();
}

void CUIPdaWnd::UpdatePdaEquip()
{
	if (Device.Paused())
		return;

	auto* actor = Actor();
	auto* pda = actor ? actor->GetPDA() : nullptr;
	// A saved/auto-selected PDA isn't an open 3D PDA session.
	if (!IsShown() && !m_pdaRequestedSlot && pda && actor->g_Alive() &&
		actor->inventory().GetNextActiveSlot() == PDA_SLOT)
	{
		actor->inventory().Activate(NO_ACTIVE_SLOT);
		return;
	}
	if (m_pdaHeldMode && (!pda || !actor->g_Alive() || !actor->HUDview() || !pda->HasPdaScreen() ||
		(!m_pdaEquipPending && !pda->CanRenderPdaScreen())))
		ResetPdaInputMode(true);
	if (m_pdaHeldMode && GetHolder() && GetHolder()->TopInputReceiver() == this)
	{
		if (m_pdaFocused)
			GetUICursor().Show();
		else
			GetUICursor().Hide();
	}
	if (!m_pdaEquipPending && !m_pdaRequestedSlot)
		return;
	if (m_pdaRequestedSlot && (!IsShown() || !pda || !actor->HUDview() || !pda->HasPdaScreen()))
		m_pdaReleasePending = true;

	if (m_pdaReleasePending)
	{
		if (actor && actor->g_Alive())
		{
			auto& inventory = actor->inventory();
			// If the player has already selected something else, don't override it.
			if (inventory.GetNextActiveSlot() == PDA_SLOT)
			{
				const u16 restore = m_pdaRestoreSlot && inventory.ItemFromSlot(m_pdaRestoreSlot)
					? m_pdaRestoreSlot : NO_ACTIVE_SLOT;
				inventory.Activate(restore);
				if (inventory.GetNextActiveSlot() == PDA_SLOT)
					return; // Busy HUD: retry on the next main game frame.
			}
		}
		m_pdaReleasePending = false;
		m_pdaRequestedSlot = false;
		return;
	}

	if (!IsShown() || !m_pdaEquipPending)
		return;
	if (!pda || !actor->g_Alive() || !actor->HUDview())
	{
		Msg("* 3D PDA: no local first-person PDA; using 2D");
		m_pdaEquipPending = false;
		return;
	}
	if (!pda->HasPdaScreen())
	{
		m_pdaEquipPending = false;
		return;
	}

	const u32 now = Device.dwTimeGlobal;
	auto& inventory = actor->inventory();
	if (m_pdaScreenReported)
	{
		m_pdaEquipPending = false;
		return;
	}
	if (now - m_pdaEquipStarted >= 3000)
	{
		auto* active = inventory.ActiveItem();
		auto* activeHud = active ? active->cast_hud_item() : nullptr;
		Msg("! 3D PDA: equip timeout (active=%u, next=%u, pda_state=%u, slot_allowed=%d, slot_blocked=%d, active_hud_state=%d)",
			unsigned(inventory.GetActiveSlot()), unsigned(inventory.GetNextActiveSlot()), unsigned(pda->GetState()),
			int(inventory.CanActivateSlot(PDA_SLOT)), int(inventory.IsSlotBlocked(pda)),
			activeHud ? int(activeHud->GetState()) : -1);
		m_pdaEquipPending = false;
		m_pdaReleasePending = m_pdaRequestedSlot;
		ResetPdaInputMode(true);
		return;
	}
	if (now < m_pdaEquipNextTry || m_pdaRequestedSlot || inventory.GetActiveSlot() == PDA_SLOT ||
		inventory.GetNextActiveSlot() == PDA_SLOT)
		return;

	m_pdaEquipNextTry = now + 200;
	const auto previous = inventory.GetActiveSlot();
	inventory.Activate(PDA_SLOT);
	if (inventory.GetNextActiveSlot() == PDA_SLOT)
	{
		m_pdaRestoreSlot = previous;
		m_pdaRequestedSlot = true;
		Msg("* 3D PDA: equip queued (previous slot=%u)", unsigned(previous));
	}
}

void CUIPdaWnd::Update()
{
	inherited::Update();
	if (m_pActiveDialog)
		m_pActiveDialog->Update();
	if (m_clock)
		m_clock->TextItemControl().SetText(InventoryUtilities::GetGameTimeAsString(InventoryUtilities::etpTimeToMinutes).c_str());

	Device.seqParallel.push_back(xr_make_delegate(pUILogsWnd, &CUILogsWnd::PerformWork));
}

void CUIPdaWnd::SetActiveSubdialog(const shared_str& section)
{
	CloseStalkerProfile();
	if ( m_pActiveDialog )
	{
		if (UIMainPdaFrame->IsChild(m_pActiveDialog))
			UIMainPdaFrame->DetachChild( m_pActiveDialog );
		m_pActiveDialog->Show( false );
	}

	if ((m_progressionView && section == "eptEncyclopedia") || (m_ranksView && section == "eptProgression") ||
		(m_researchView && section == "eptResearch"))
	{
		if (section == "eptResearch")
			m_pActiveDialog = m_researchView;
		else if (section == "eptProgression")
			m_pActiveDialog = m_ranksView;
		else
			m_pActiveDialog = m_progressionView;
		UIMainPdaFrame->AttachChild(m_pActiveDialog);
		m_pActiveDialog->Show(true);
		m_pActiveDialog->BeginOpeningAnimation();
		m_sActiveSection = section;
		m_progressionRow = 0;
		if (m_pActiveDialog == m_ranksView)
			FillRankList();
		if (m_pActiveDialog == m_progressionView)
			FillArticleList();
		if (UITabControl->GetActiveId() != section)
			UITabControl->SetActiveTab(section);
		SetActiveCaption();
		return;
	}

	if ( section == "eptTasks" )
	{
		m_pActiveDialog = pUITaskWnd;
	}
	else if ( section == "eptFractionWar" )
	{
		m_pActiveDialog = pUIFactionWarWnd;
	}
	else if (section == "eptContacts")
	{
		m_pActiveDialog = UIPdaContactsWnd;
	}
	else if (section == "eptRanking")
	{
		if (IsGameTypeSingle()) {
			m_pActiveDialog = pUIRankingWnd;
		}
	}
	else if ( section == "eptLogs" )
	{
		m_pActiveDialog = pUILogsWnd;
	}
	if (m_isSetActiveSubdialog)
	{
		luabind::functor<CUIDialogWndEx*> funct;
		R_ASSERT2(ai().script_engine().functor(m_onSetActiveSubdialog, funct), "failed to get OnSetActiveSubdialog functor");

		CUIDialogWndEx* ret = funct((LPCSTR)section.c_str());
		CUIWindow* pScriptWnd = ret ? smart_cast<CUIWindow*>(ret) : (0);
		if (pScriptWnd)
			m_pActiveDialog = pScriptWnd;
		
			if (m_pActiveDialog)
			{
				if (!UIMainPdaFrame->IsChild(m_pActiveDialog))
					UIMainPdaFrame->AttachChild(m_pActiveDialog);
				m_pActiveDialog->Show(true);
				m_pActiveDialog->BeginOpeningAnimation();
				m_sActiveSection = section;
				SetActiveCaption();
			}
			else {
				m_sActiveSection = "";
			}
	}
	else
	{
		if (!UIMainPdaFrame->IsChild(m_pActiveDialog))
			UIMainPdaFrame->AttachChild(m_pActiveDialog);
		m_pActiveDialog->Show(true);
		m_pActiveDialog->BeginOpeningAnimation();

		if (UITabControl->GetActiveId() != section)
		{
			UITabControl->SetActiveTab(section);
		}
		m_sActiveSection = section;
		SetActiveCaption();
	}
}

void CUIPdaWnd::SetActiveCaption()
{
	TABS_VECTOR*	btn_vec		= UITabControl->GetButtonsVector();
	TABS_VECTOR::iterator it_b	= btn_vec->begin();
	TABS_VECTOR::iterator it_e	= btn_vec->end();
	for ( ; it_b != it_e; ++it_b )
	{
		if ( (*it_b)->m_btn_id == m_sActiveSection )
		{
			LPCSTR cur = (*it_b)->TextItemControl()->GetText();
			string256 buf;
			xr_strconcat(buf, m_caption_const.c_str(), cur );
			SetCaption( buf );
			return;
		}
	}
}

void CUIPdaWnd::Show_SecondTaskWnd( bool status )
{
	if ( status )
	{
		SetActiveSubdialog( "eptTasks" );
	}
	pUITaskWnd->Show_TaskListWnd( status );
}

void CUIPdaWnd::Show_MapLegendWnd( bool status )
{
	if ( status )
	{
		SetActiveSubdialog( "eptTasks" );
	}
	pUITaskWnd->ShowMapLegend( status );
}

void CUIPdaWnd::Draw()
{
    if (m_renderOnHudFrame == Device.dwFrame)
        return;
    if (m_pdaEquipPending)
    {
        if (GetHolder() && GetHolder()->TopInputReceiver() == this)
            GetUICursor().SuppressSceneCursorForFrame();
        return;
    }
    DrawContents();
}

void CUIPdaWnd::DrawOnHud()
{
    FadeDrawScope fade(*this);
    if (!m_pdaScreenReported)
    {
        m_pdaScreenReported = true;
        Msg("* 3D PDA: drawing models/pda screen (%s)",
            m_pdaScreenBackground ? "pda/pda_screen.dds" : "using the configured PDA UI background");
    }
    if (m_pdaScreenBackground)
    {
        m_pdaScreenBackground->Draw();
        // Hide only the old bezel texture, not its tab/content children.
        UIMainPdaFrame->TextureOff();
    }
    DrawContents();
    if (m_pdaScreenBackground)
        UIMainPdaFrame->TextureOn();
    if (GetHolder() && GetHolder()->TopInputReceiver() == this)
    {
        if (IsPdaFocused())
            GetUICursor().DrawInRenderTarget();
        else
            GetUICursor().SuppressSceneCursorForFrame();
    }
}

void CUIPdaWnd::DrawContents()
{
    PrepareStalkerProfile();
    inherited::Draw();
    DrawHint();
    UINoice->Draw();
}

void CUIPdaWnd::DrawHint()
{
	if (m_sActiveSection == "eptTasks")
	{
		pUITaskWnd->DrawHint();
	}
	else if (m_sActiveSection == "eptFractionWar")
	{
		//m_hint_wnd->Draw();
	}
	else if (m_sActiveSection == "eptRanking")
	{
		pUIRankingWnd->DrawHint();
	}
	else if (m_sActiveSection == "eptLogs")
	{

	}
	else if (m_sActiveSection == "eptContacts")
	{

	}
	m_hint_wnd->Draw();
}

void CUIPdaWnd::UpdatePda()
{
	pUILogsWnd->UpdateNews();

	if (m_sActiveSection == "eptTasks")
	{
		pUITaskWnd->ReloadTaskInfo();
	}
}

void CUIPdaWnd::UpdateRankingWnd()
{
	pUIRankingWnd->Update();
}

void CUIPdaWnd::Reset()
{
	inherited::ResetAll		();

	if ( pUITaskWnd )		pUITaskWnd->ResetAll();
	if ( pUIFactionWarWnd )	pUIFactionWarWnd->ResetAll();
	if ( UIPdaContactsWnd )	UIPdaContactsWnd->ResetAll();
	if ( pUIRankingWnd )	pUIRankingWnd->ResetAll();
	if ( pUILogsWnd )		pUILogsWnd->ResetAll();
}

void CUIPdaWnd::SetCaption( LPCSTR text )
{
	m_caption->TextItemControl()->SetText( text );
}

void RearrangeTabButtons(CUITabControl* pTab)
{
	TABS_VECTOR *	btn_vec		= pTab->GetButtonsVector();
	if (btn_vec->empty()) return;
	TABS_VECTOR::iterator it	= btn_vec->begin();
	TABS_VECTOR::iterator it_e	= btn_vec->end();

	Fvector2					pos;
	pos.set						((*it)->GetWndPos());
	float						size_x;

	for ( ; it != it_e; ++it )
	{
		(*it)->SetWndPos		(pos);
		(*it)->AdjustWidthToText();
		size_x					= (*it)->GetWndSize().x + 30.0f;
		(*it)->SetWidth			(size_x);
		pos.x					+= size_x - 6.0f;
	}
	
	pTab->SetWidth( pos.x + 5.0f );
	pos.x = pTab->GetWndPos().x - pos.x;
	pos.y = pTab->GetWndPos().y;
	pTab->SetWndPos( pos );
}

void CUIPdaWnd::FillRankList()
{
	m_rankList->Clear();
	m_profileButton->Show(false);
	if (!Actor() || !ai().get_alife())
		return;

	struct RankEntry { u16 id; int rank; xr_string name; };
	xr_vector<RankEntry> entries;
	for (const auto& [id, object] : ai().alife().objects().objects())
	{
		if (auto* human = smart_cast<CSE_ALifeHumanStalker*>(object))
		{
			if (!human->m_character_name.empty() && human->g_Alive())
				entries.push_back({id, human->CSE_ALifeTraderAbstract::m_rank, human->m_character_name});
		}
		else if (id == Actor()->ID())
			entries.push_back({id, Actor()->Rank(), Actor()->Name()});
	}
	std::sort(entries.begin(), entries.end(), [](const RankEntry& a, const RankEntry& b)
	{
		return a.rank != b.rank ? a.rank > b.rank : a.id < b.id;
	});
	const auto player = std::find_if(entries.begin(), entries.end(), [](const RankEntry& entry)
	{
		return entry.id == Actor()->ID();
	});
	const auto playerIndex = size_t(std::distance(entries.begin(), player));
	for (size_t i = 0; i < entries.size() && i < 20; ++i)
	{
		// SoC/OGSR reserve the twentieth displayed row for the actor if needed.
		const size_t place = i == 19 && player != entries.end() && playerIndex > i ? playerIndex : i;
		const auto& entry = entries[place];
		string32 placeText, rankText;
		xr_sprintf(placeText, "%u.", unsigned(place + 1));
		xr_sprintf(rankText, "%d", entry.rank);
		auto* row = m_rankList->AddTextItem(placeText);
		row->SetTAG(entry.id);
		row->GetTextItem()->SetWidth(51.f);
		if (entry.id == Actor()->ID())
			row->SetTextColor(color_rgba(220, 130, 115, 255));
		auto* name = row->AddTextField(entry.name.c_str(), 292.f);
		name->SetEllipsis(true);
		row->AddTextField(rankText, 45.f)->SetTextAlignment(ETextAlignment::alRight);
	}
	if (!entries.empty())
		m_rankList->SetSelectedIDX(0);
	ShowRankSelection();
}

void CUIPdaWnd::ShowRankSelection()
{
	auto* entry = m_rankList->GetSelectedItem();
	if (!entry || !Actor())
		return;
	const u16 id = u16(entry->GetTAG());
	m_profileButton->Show(true);
	m_profileButton->Enable(true);
	if (id == Actor()->ID())
	{
		m_rankProfile->Show(true);
		m_rankProfile->InitCharacter(Actor());
		return;
	}
	if (!ai().get_alife())
		return;
	auto* trader = smart_cast<CSE_ALifeTraderAbstract*>(ai().alife().objects().object(id, true));
	const bool hasProfile = trader && trader->character_profile().size() && trader->specific_character().size();
	m_rankProfile->Show(true);
	if (!hasProfile)
		m_rankProfile->ClearInfo();
	if (hasProfile)
		m_rankProfile->InitCharacter(id, *trader);
}

void CUIPdaWnd::OpenStalkerProfile()
{
	const auto* actor = Actor();
	auto* entry = m_rankList->GetSelectedItem();
	if (!actor || !entry)
		return;
	CloseStalkerProfile();
	m_profileId = u16(entry->GetTAG());
	CSE_ALifeDynamicObject* entity = ai().get_alife() ? ai().alife().objects().object(m_profileId, true) : nullptr;
	auto* trader = smart_cast<CSE_ALifeTraderAbstract*>(entity);
	CCharacterInfo profile;
	const bool player = m_profileId == actor->ID();
	bool available = false;
	if (player)
		available = !Actor()->CharacterInfo().IsProfilePrivate();
	else if (trader && trader->character_profile().size() && trader->specific_character().size())
	{
		profile.Init(trader);
		available = !profile.IsProfilePrivate();
	}
	m_profileOpen = true;
	m_ranksView->Show(false);
	m_stalkerProfile->Show(true);
	m_stalkerProfile->BeginOpeningAnimation();
	m_profileViewport->Show(false);
	m_profileUnavailable->Show(!available);
	m_profileLock->Show(!available);
	m_stalkerDossier->Show(available);
	m_profileWeapons->Show(available);
	if (!available)
		return;
	if (player)
		m_stalkerDossier->InitCharacter(Actor());
	else
		m_stalkerDossier->InitCharacter(m_profileId, *trader);

	xr_string weapons = CStringTable().translate("st_modeix_profile_weapons").c_str();
	auto* online = Level().Objects.net_Find(m_profileId);
	auto* gameObject = online ? online->cast_game_object() : nullptr;
	auto* owner = gameObject ? gameObject->cast_inventory_owner() : nullptr;
	if (owner)
	{
		for (auto* item : owner->inventory().m_all)
			if (item->cast_weapon())
			{
				weapons += "\\n";
				weapons += item->NameItem();
			}
	}
	else if (entity)
	{
		const auto& registry = ai().alife().objects();
		for (const u16 id : entity->children)
			if (auto* item = smart_cast<CSE_ALifeItemWeapon*>(registry.object(id, true)))
			{
				weapons += "\\n";
				const auto section = item->name();
				const auto title = READ_IF_EXISTS(pSettings, r_string, section, "inv_name", section);
				weapons += CStringTable().translate(title).c_str();
			}
	}
	ShowPdaText(*m_profileWeapons, weapons.c_str());
	if (!::Render->SupportsItemPreview())
		return;
	auto* serverVisual = entity ? entity->visual() : nullptr;
	const LPCSTR model = serverVisual ? serverVisual->get_visual() : nullptr;
	string_path file;
	if (model && *model && (FS.exist(file, "$game_meshes$", model) || FS.exist(file, "$game_meshes$", model, ".ogf")))
		m_profileModel = ::Render->model_Create(model);
}

void CUIPdaWnd::CloseStalkerProfile()
{
	if (!m_profileOpen)
		return;
	m_profileOpen = false;
	m_stalkerProfile->Show(false);
	m_ranksView->Show(true);
	if (m_profileModel)
		::Render->model_Delete(m_profileModel);
	m_profileId = u16(-1);
}

void CUIPdaWnd::PrepareStalkerProfile()
{
	if (!m_profileOpen || !m_stalkerDossier->IsShown() || !::Render->SupportsItemPreview())
		return;
	auto* object = Level().Objects.net_Find(m_profileId);
	auto* visual = object && object->Visual() ? object->Visual() : m_profileModel;
	Fmatrix rotation;
	rotation.setHPB(deg2rad(155.f), deg2rad(-4.f), 0.f);
	const float aspect = UI().ClientToScreenScaledY(m_profileViewport->GetHeight()) /
		UI().ClientToScreenScaledX(m_profileViewport->GetWidth());
	const bool rendered = visual && ::Render->RenderItemPreview(visual, rotation, .9f, aspect);
	if (rendered && !m_profileTextureReady)
	{
		m_profileViewport->CreateShader("$user$item_inspect", "hud\\default");
		m_profileViewport->SetTextureRect(Frect().set(0.f, 0.f, 720.f, 360.f));
		m_profileViewport->SetStretchTexture(true);
		m_profileViewport->TextureOn();
		m_profileTextureReady = true;
	}
	m_profileViewport->Show(rendered);
}

namespace
{
// SoC/OGSR use <article> and <article_disable> in [info_portions].
// CoP already saves acquired info portions, so the encyclopedia can resolve the
// links against that registry without changing the save format.
shared_str PdaArticleReadMarker(const shared_str& id)
{
	xr_string marker = "modeix_pda_read_";
	marker += id.c_str();
	return shared_str(marker.c_str());
}

struct PdaArticleLinks
{
	xr_vector<shared_str> unlock;
	xr_vector<shared_str> disable;
};

xr_map<shared_str, PdaArticleLinks> LoadPdaArticleLinks()
{
	xr_map<shared_str, PdaArticleLinks> links;
	const LPCSTR files = READ_IF_EXISTS(pSettings, r_string, "info_portions", "files", nullptr);
	if (!files)
		return links;
	for (int i = 0; i < _GetItemCount(files); ++i)
	{
		string_path filename;
		_GetItem(files, i, filename);
		xr_string path = filename;
		path += ".xml";
		CUIXml xml;
		xml.Load(CONFIG_PATH, "gameplay", path.c_str());
		const int count = xml.GetNodesNum(xml.GetRoot(), "info_portion");
		for (int row = 0; row < count; ++row)
		{
			auto* node = xml.NavigateToNode("info_portion", row);
			const shared_str id = xml.ReadAttrib(node, "id", "");
			if (!id.size())
				continue;
			for (LPCSTR tag : {"article", "article_disable"})
				for (int n = 0; n < xml.GetNodesNum(node, tag); ++n)
				{
					const shared_str article = xml.Read(node, tag, n, "");
					if (!article.size())
						continue;
					auto& link = links[article];
					(!strcmp(tag, "article_disable") ? link.disable : link.unlock).push_back(id);
				}
		}
	}
	return links;
}
}

void CUIPdaWnd::FillArticleList()
{
	m_articleList->RemoveAll();
	m_articleTitle->SetTextST("st_pr_encyclopedia");
	m_articleIds.clear();
	ShowPdaText(*m_articleDetail, nullptr);
	if (!Actor())
		return;

	struct Entry { shared_str id; shared_str group; shared_str title; };
	xr_vector<Entry> entries;
	const auto links = LoadPdaArticleLinks();
	const auto known = [](const xr_vector<shared_str>& infos)
	{
		return std::any_of(infos.begin(), infos.end(), [](const shared_str& info) { return Actor()->HasInfo(info); });
	};
	CEncyclopediaArticle article;
	CStringTable strings;
	for (int i = 0; i <= CEncyclopediaArticle::GetMaxIndex(); ++i)
	{
		const auto* entry = CEncyclopediaArticle::GetByIndex(i);
		auto* xml = entry->_xml;
		xml->SetLocalRoot(xml->GetRoot());
		auto* node = xml->NavigateToNode("article", entry->pos_in_file);
		if (!node)
			continue;
		const auto link = links.find(entry->id);
		if (link != links.end() && ((!link->second.unlock.empty() && !known(link->second.unlock)) || known(link->second.disable)))
			continue;
		const shared_str info = xml->ReadAttrib(node, "unlock_info", "");
		const shared_str disable = xml->ReadAttrib(node, "disable_info", "");
		if ((info.size() && !Actor()->HasInfo(info)) || (disable.size() && Actor()->HasInfo(disable)))
			continue;
		article.Load(entry->id);
		const auto* data = article.data();
		if (data->articleType != ARTICLE_DATA::eEncyclopediaArticle)
			continue;
		const auto group = data->group.size() ? strings.translate(data->group) : strings.translate("st_pr_encyclopedia");
		entries.push_back({entry->id, group, data->name});
	}
	std::stable_sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b)
	{
		return xr_strcmp(a.group.c_str(), b.group.c_str()) < 0;
	});
	for (const auto& entry : entries)
	{
		CreateTreeBranch(entry.group, entry.title, m_articleList, int(m_articleIds.size()),
			m_articleGroupFont, m_articleGroupColor, m_articleItemFont, m_articleItemColor,
			Actor()->HasInfo(PdaArticleReadMarker(entry.id)));
		m_articleIds.push_back(entry.id);
	}
	m_articleList->ScrollToBegin();
}

void CUIPdaWnd::ShowArticle()
{
	if (!Actor() || size_t(m_progressionRow) >= m_articleIds.size())
		return;
	CEncyclopediaArticle article;
	const auto& id = m_articleIds[m_progressionRow];
	const auto marker = PdaArticleReadMarker(id);
	if (!Actor()->HasInfo(marker))
		Actor()->CInventoryOwner::OnReceiveInfo(marker);
	article.Load(id);
	auto* data = article.data();
	CStringTable strings;
	m_articleTitle->SetText(strings.translate(data->name).c_str());
	ShowPdaText(*m_articleDetail, nullptr);
	auto& image = data->image;
	if (image.GetShader() && image.GetShader()->inited())
	{
		auto* icon = new CUIStatic();
		icon->SetShader(image.GetShader());
		const auto& rect = image.GetUIStaticItem().GetTextureRect();
		icon->SetTextureRect(rect);
		const float scale = _min(1.f, m_articleDetail->GetDesiredChildWidth() / _max(1.f, rect.width()));
		icon->SetWndSize(Fvector2().set(rect.width() * scale, rect.height() * scale));
		icon->SetStretchTexture(true);
		icon->TextureOn();
		m_articleDetail->AddWindow(icon, true);
	}
	auto* text = new CUITextWnd();
	text->SetWidth(m_articleDetail->GetDesiredChildWidth());
	text->SetFont(m_articleItemFont);
	text->SetTextColor(m_articleItemColor);
	text->SetTextComplexMode(true);
	text->SetText(strings.translate(data->text.c_str()).c_str());
	text->AdjustHeightToText();
	m_articleDetail->AddWindow(text, true);
	m_articleDetail->ScrollToBegin();
}

namespace
{
bool IsPdaWalkAction(EGameActions action)
{
	return action == kFWD || action == kBACK || action == kSPRINT_TOGGLE ||
		action == kACCEL || action == kJUMP || action == kCROUCH;
}
}

bool CUIPdaWnd::OnMouseAction(float x, float y, EUIMessages message)
{
	if (m_pdaHeldMode)
	{
		auto* actor = Actor();
		auto* pda = actor ? actor->GetPDA() : nullptr;
		if (message == WINDOW_RBUTTON_DOWN)
		{
			if (pda && pda->CanRenderPdaScreen())
			{
				m_pdaFocused = !m_pdaFocused;
				if (m_pdaFocused)
				{
					actor->StopAnyMove();
					GetUICursor().Show();
				}
				else
				{
					if (m_pdaClickDown)
						CUIDialogWnd::OnMouseAction(x, y, WINDOW_LBUTTON_UP);
					m_pdaClickDown = false;
					GetUICursor().Hide();
				}
			}
			return true;
		}
		if (message == WINDOW_RBUTTON_UP || !m_pdaFocused)
			return true;
		if (pda && (message == WINDOW_LBUTTON_DOWN || (m_pdaClickDown && message == WINDOW_LBUTTON_UP)))
		{
			m_pdaClickDown = message == WINDOW_LBUTTON_DOWN;
			pda->PlayPdaClick(m_pdaClickDown);
		}
	}
	CUIDialogWnd::OnMouseAction(x, y, message);
	return true;
}

bool CUIPdaWnd::OnKeyboardHold(int dik)
{
	if (m_pdaHeldMode && !m_pdaFocused)
		return !IsPdaWalkAction(get_binded_action(dik));
	return CUIDialogWnd::OnKeyboardHold(dik);
}

bool CUIPdaWnd::OnKeyboardAction(int dik, EUIMessages keyboard_action)
{
	if (is_binded(kACTIVE_JOBS, dik) || (m_pdaHeldMode && is_binded(kQUIT, dik)))
	{
		if ( WINDOW_KEY_PRESSED == keyboard_action )
			HideDialog();

		return true;
	}	

	if (m_pdaHeldMode)
	{
		const auto action = get_binded_action(dik);
		if (action == kL_STRAFE || action == kR_STRAFE)
			return true;
		if (!m_pdaFocused && dik != SDL_SCANCODE_ESCAPE)
			return !IsPdaWalkAction(action);
	}

    if (dik == SDL_SCANCODE_TAB && (SDL_GetModState() & SDL_KMOD_CTRL))
    {
        if (keyboard_action == WINDOW_KEY_PRESSED)
        {
            const auto& tabs = *UITabControl->GetButtonsVector();
            const int count = static_cast<int>(tabs.size());
            const bool backwards = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
            int current = backwards ? 0 : count - 1;
            for (int i = 0; i < count; ++i)
                if (m_sActiveSection == tabs[i]->m_btn_id) { current = i; break; }
            const int step = backwards ? count - 1 : 1;
            for (int i = 1; i <= count; ++i)
            {
                auto* button = tabs[(current + i * step) % count];
                if (button->IsShown() && button->IsEnabled())
                {
                    UITabControl->SetActiveTab(button->m_btn_id);
                    break;
                }
            }
        }
        return true;
    }

	if (m_researchView && m_pActiveDialog == m_researchView && m_researchView->OnKeyboardAction(dik, keyboard_action))
		return true;
	if (keyboard_action == WINDOW_KEY_PRESSED && m_progressionView &&
		m_pActiveDialog == m_progressionView && m_sActiveSection == "eptEncyclopedia" && !m_articleIds.empty() &&
		(dik == SDL_SCANCODE_LEFT || dik == SDL_SCANCODE_RIGHT))
	{
		const int count = int(m_articleIds.size());
		m_progressionRow = (m_progressionRow + (dik == SDL_SCANCODE_RIGHT ? 1 : count - 1)) % count;
		ShowArticle();
		return true;
	}
	return inherited::OnKeyboardAction(dik,keyboard_action);
}
