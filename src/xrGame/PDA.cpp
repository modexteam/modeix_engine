#include "StdAfx.h"
#include "pch_script.h"
#include "PDA.h"
#include "../xrPhysics/PhysicsShell.h"
#include "Entity.h"
#include "Actor.h"
#include "Inventory.h"

#include "xrServer.h"
#include "xrServer_Objects_ALife_Items.h"
#include "Level.h"

#include "specific_character.h"
#include "alife_registry_wrappers.h"
#include "../xrScripts/script_engine.h"

#include "ui/UIGameCustom.h"
#include "ui/UIPdaWnd.h"

CPda::CPda(void)						
{										
	m_idOriginalOwner		= u16(-1);
	m_SpecificChracterOwner = nullptr;
	TurnOff					();
}

CPda::~CPda() 
{}

BOOL CPda::net_Spawn(CSE_Abstract* DC) 
{
	inherited::net_Spawn		(DC);
	CSE_Abstract				*abstract = (CSE_Abstract*)(DC);
	CSE_ALifeItemPDA			*pda = smart_cast<CSE_ALifeItemPDA*>(abstract);
	R_ASSERT					(pda);
	m_idOriginalOwner			= pda->m_original_owner;
	m_SpecificChracterOwner		= pda->m_specific_character;

	return						(TRUE);
}

void CPda::net_Destroy() 
{
	inherited::net_Destroy		();
	TurnOff						();
	feel_touch.clear			();
	UpdateActiveContacts		();
}

void CPda::Load(LPCSTR section)
{
	CInventoryItemObject::Load(section);

	m_bHudConfigured = false;
	if (pSettings->line_exist(section, "hud") && pSettings->line_exist(section, "animation_slot"))
	{
		const auto hud = pSettings->r_string(section, "hud");
		if (pSettings->section_exist(hud) && pSettings->line_exist(hud, "item_visual"))
		{
			string_path mesh;
			m_bHudConfigured = !!FS.exist(mesh, "$game_meshes$", pSettings->r_string(hud, "item_visual"));
		}
	}
	m_screenRenderTarget = m_bHudConfigured && READ_IF_EXISTS(pSettings, r_bool, section, "pda_screen_rt", false);

	if (m_bHudConfigured)
	{
		CHudItem::Load(section);
		m_pdaFocusOffset = READ_IF_EXISTS(pSettings, r_fvector3, section, "pda_focus_offset", Fvector().set(0.f, 0.015f, -0.12f));
		for (LPCSTR key : {"snd_draw", "snd_holster", "snd_btn_press", "snd_btn_release"})
			if (pSettings->line_exist(section, key))
				m_sounds.LoadSound(section, key, key);
	}

	m_fRadius = pSettings->r_float(section, "radius");
	m_functor_str = READ_IF_EXISTS(pSettings, r_string, section, "play_function", "");
}

bool CPda::ActivateItem()
{
	return m_bHudConfigured ? CHudItemObject::ActivateItem() : CInventoryItem::ActivateItem();
}

void CPda::DeactivateItem()
{
	if (m_bHudConfigured)
		CHudItemObject::DeactivateItem();
	else
		CInventoryItem::DeactivateItem();
}

void CPda::OnEvent(NET_Packet& P, u16 type)
{
	if (m_bHudConfigured)
		CHudItemObject::OnEvent(P, type);
	else
		CInventoryItemObject::OnEvent(P, type);
}

void CPda::UpdateCL()
{
	if (m_bHudConfigured)
		CHudItemObject::UpdateCL();
	else
		CInventoryItemObject::UpdateCL();
}

void CPda::OnMoveToRuck(const SInvItemPlace& prev)
{
	if (m_bHudConfigured)
		CHudItemObject::OnMoveToRuck(prev);
	else
		CInventoryItemObject::OnMoveToRuck(prev);
}

void CPda::renderable_Render()
{
	if (m_bHudConfigured)
		CHudItemObject::renderable_Render();
	else
		CInventoryItemObject::renderable_Render();
}

void CPda::on_renderable_Render()
{
	CInventoryItemObject::renderable_Render();
}

void CPda::UpdateXForm()
{
	CInventoryItem::UpdateXForm();
}

void CPda::OnActiveItem()
{
	if (!m_bHudConfigured || !H_Parent() ||
		H_Parent() != Level().CurrentControlEntity())
		return;

	auto* ui = CurrentGameUI();
	if (HasPdaScreen() && ui && ui->PdaMenu().IsShown())
		SwitchState(eShowing);
}

void CPda::OnHiddenItem()
{ 
	if (auto* game_ui = CurrentGameUI())
		game_ui->PdaMenu().SetRenderOnHud(false);
	if (!m_bHudConfigured || !H_Parent() ||
		H_Parent() != Level().CurrentControlEntity())
		return;

	if (!IsHidden() && !IsHiding())
		SwitchState(eHiding);
}

void CPda::OnStateSwitch(u32 S)
{
	inherited::OnStateSwitch(S);

	if (!m_bHudConfigured ||
		H_Parent() != Level().CurrentControlEntity() ||
		!g_player_hud)
		return;

	switch (S)
	{
	case eShowing:
	{
		m_pdaFocusBlend = 0.f;
		g_player_hud->attach_item(this);
		PlayPdaSound("snd_draw");

		if (PlayHUDMotion("anm_show", EHudMixType::eNoMix, S))
			SetPending(TRUE);
		else
		{
			SetPending(FALSE);
			SwitchState(eIdle);
		}
		break;
	}

	case eHiding:
	{
		PlayPdaSound("snd_holster");
		if (PlayHUDMotion("anm_hide", EHudMixType::eMixAll, S))
			SetPending(TRUE);
		else
		{
			SetPending(FALSE);
			SwitchState(eHidden);
		}
		break;
	}

	case eIdle:
		PlayAnimIdle();
		SetPending(FALSE);
		break;

	case eHidden:
		if (HudItemData())
			g_player_hud->detach_item(this);

		SetPending(FALSE);
		break;
	}
}

void CPda::OnAnimationEnd(u32 state)
{
	inherited::OnAnimationEnd(state);

	if (!m_bHudConfigured ||
		H_Parent() != Level().CurrentControlEntity())
		return;

	switch (state)
	{
	case eShowing:
		SwitchState(eIdle);
		break;

	case eHiding:
		SwitchState(eHidden);
		break;
	}
}

bool CPda::render_item_3d_ui_query()
{
	// The PDA uses a dedicated screen pass, not the detector HUD pass.
	return false;
}

void CPda::render_item_3d_ui()
{}

u32 g_3d_pda = 0;

bool CPda::HasPdaScreen() const
{
	// R1 is selected when neither the R2 nor the R4 renderer flag is set.
	return g_3d_pda && m_screenRenderTarget &&
		(psDeviceFlags.test(rsR4) || !psDeviceFlags.test(rsR2));
}

bool CPda::CanEquipPdaScreen() const
{
	if (!HasPdaScreen())
	{
		Msg("* 3D PDA: using 2D (g_3d_pda=%s, hud_configured=%d, pda_screen_rt=%d, renderer=%s)",
			g_3d_pda ? "true" : "false", int(m_bHudConfigured), int(m_screenRenderTarget),
			psDeviceFlags.test(rsR4) ? "R4" : psDeviceFlags.test(rsR2) ? "R2 (unsupported)" : "R1");
		return false;
	}

	auto* hands = g_player_hud ? g_player_hud->GetModel() : nullptr;
	if (!hands)
	{
		Msg("! 3D PDA: HUD hand model is not loaded; keeping the 2D PDA");
		return false;
	}

	// Camera effects in anims/ are not cycles on the HUD hand skeleton.
	for (LPCSTR alias : {"anm_show", "anm_idle", "anm_hide"})
	{
		if (!pSettings->line_exist(HudSection().c_str(), alias))
		{
			Msg("! 3D PDA: missing %s in [%s]; keeping the 2D PDA", alias, HudSection().c_str());
			return false;
		}
		string512 motion;
		_GetItem(pSettings->r_string(HudSection().c_str(), alias), 0, motion);
		if (!hands->ID_Cycle_Safe(motion).valid())
		{
			Msg("! 3D PDA: missing HUD hand motion '%s'; keeping the 2D PDA", motion);
			return false;
		}
	}
	return true;
}

bool CPda::CanRenderPdaScreen()
{
	const auto* actor = Actor();
	if (!HasPdaScreen() || !actor || H_Parent() != actor || H_Parent() != Level().CurrentViewEntity() ||
		H_Parent() != Level().CurrentControlEntity() || !HudItemData() || GetState() != eIdle)
		return false;
	// A still-attached device can be on its way out while the active slot changes.
	if (actor->inventory().ActiveItem() != this || actor->inventory().GetNextActiveSlot() != PDA_SLOT)
		return false;
	auto* ui = CurrentGameUI();
	return ui && ui->PdaMenu().IsShown();
}

void CPda::PlayPdaSound(LPCSTR alias)
{
	if (m_sounds.FindSoundItem(alias, false))
		m_sounds.PlaySound(alias, Position(), H_Root(), true);
}

void CPda::PlayPdaClick(bool pressed)
{
	PlayPdaSound(pressed ? "snd_btn_press" : "snd_btn_release");
}

void CPda::UpdateHudAdditonal(Fmatrix& trans)
{
	if (m_pdaFocusFrame != Device.dwFrame)
	{
		m_pdaFocusFrame = Device.dwFrame;
		auto* ui = CurrentGameUI();
		const bool focused = GetState() == eIdle && ui && ui->PdaMenu().IsPdaFocused() && HasPdaScreen();
		m_pdaFocusBlend += (focused ? 1.f : -1.f) * Device.fTimeDelta / 0.20f;
		clamp(m_pdaFocusBlend, 0.f, 1.f);
	}
	const float blend = m_pdaFocusBlend * m_pdaFocusBlend * (3.f - 2.f * m_pdaFocusBlend);
	Fmatrix offset;
	offset.translate(m_pdaFocusOffset.x * blend, m_pdaFocusOffset.y * blend, m_pdaFocusOffset.z * blend);
	trans.mulB_43(offset);
}

void CPda::DrawPdaScreen()
{
	if (auto* ui = CurrentGameUI())
	{
		ui->PdaMenu().DrawOnHud();
		ui->PdaMenu().SetRenderOnHud(true);
	}
}

void CPda::shedule_Update(u32 dt)	
{
	inherited::shedule_Update	(dt);

	if(!H_Parent() || H_Parent()->getDestroy()) return;
	Position().set	(H_Parent()->Position());

	if( IsOn() && Level().CurrentEntity() && Level().CurrentEntity()->ID()==H_Parent()->ID() )
	{
		CEntityAlive* EA = H_Parent()->cast_entity_alive();
		if(!EA || !EA->g_Alive())
		{
			TurnOff();
			return;
		}

		feel_touch_update(Position(),m_fRadius);
		UpdateActiveContacts	();
	}
}

void CPda::UpdateActiveContacts	()
{
	m_active_contacts.resize(0);
	xr_vector<CObject*>::iterator it= feel_touch.begin();
	for(;it!=feel_touch.end();++it){
		CEntityAlive* pEA = (*it)->cast_entity_alive();
		if(!!pEA->g_Alive() && !pEA->cast_base_monster() && !pEA->cast_car())
		{
			m_active_contacts.push_back(*it);
		}
	}
}

void CPda::feel_touch_new(CObject* O) 
{
	if (!O || O->getDestroy()) return;
	if (!H_Parent() || H_Parent()->getDestroy()) return;

	CEntityAlive* entity_alive = O->cast_entity_alive();
	CInventoryOwner* pNewContactInvOwner = O->cast_inventory_owner();

	if (!entity_alive->cast_base_monster() && !entity_alive->cast_car() && pNewContactInvOwner)
	{
		CInventoryOwner* pOwner = H_Parent()->cast_inventory_owner(); VERIFY(pOwner);
		pOwner->NewPdaContact(pNewContactInvOwner);
	}
}

void CPda::feel_touch_delete(CObject* O) 
{
	if (!O || O->getDestroy()) return;
	if (!H_Parent() || H_Parent()->getDestroy()) return;

	CEntityAlive* entity_alive = O->cast_entity_alive();
	CInventoryOwner* pLostContactInvOwner = O->cast_inventory_owner();
	
	if (!entity_alive->cast_base_monster() && !entity_alive->cast_car() && pLostContactInvOwner)
	{
		CInventoryOwner* pOwner = H_Parent()->cast_inventory_owner(); VERIFY(pOwner);
		pOwner->LostPdaContact(pLostContactInvOwner);
	}
}

BOOL CPda::feel_touch_contact(CObject* O)
{
	if (!O || O->getDestroy()) return FALSE;

	CEntityAlive* entity_alive = O->cast_entity_alive();

	if (entity_alive && (entity_alive->cast_base_monster() || entity_alive->cast_car()))
	{
		return TRUE;
	}
	else if (CInventoryOwner* pInvOwner = O->cast_inventory_owner())
	{
		if (this != pInvOwner->GetPDA())
		{
			CEntityAlive* pEntityAlive = O->cast_entity_alive();
			if (pEntityAlive)
				return TRUE;
		}
		else
			return FALSE;
	}

	return FALSE;
}

void CPda::OnH_A_Chield() 
{
	VERIFY(IsOff());

	//âêëþ÷èòü PDA òîëüêî åñëè îíî íàõîäèòñÿ ó ïåðâîãî âëàäåëüöà
	if(H_Parent()->ID() == m_idOriginalOwner){
		TurnOn					();
		if(m_sFullName.empty()){
			m_sFullName.assign( NameItem() );
			m_sFullName += " ";
			m_sFullName += H_Parent()->cast_inventory_owner()->Name();
		}
	};
	inherited::OnH_A_Chield		();
}

void CPda::OnH_B_Independent(bool just_before_destroy)
{
	if (m_bHudConfigured)
		CHudItemObject::OnH_B_Independent(just_before_destroy);
	else
		CInventoryItemObject::OnH_B_Independent(just_before_destroy);

	TurnOff();
}


CInventoryOwner* CPda::GetOriginalOwner()
{
	CObject* pObject =  Level().Objects.net_Find(GetOriginalOwnerID());
	CInventoryOwner* pInvOwner = pObject ? pObject->cast_inventory_owner() : NULL;

	return pInvOwner;
}



void CPda::ActivePDAContacts(xr_vector<CInventoryOwner*>& res)
{
	res.resize(0);
	xr_vector<CObject*>::iterator it		= m_active_contacts.begin();
	xr_vector<CObject*>::iterator it_e		= m_active_contacts.end();

	for(;it!=it_e;++it)
	{
		CInventoryOwner* p = GetOwner(*it);
		if(p)
			res.push_back(p);
	}
}

void CPda::save(NET_Packet &output_packet)
{
	inherited::save	(output_packet);
	save_data		(m_sFullName, output_packet);
}

void CPda::load(IReader &input_packet)
{
	inherited::load	(input_packet);
	load_data		(m_sFullName, input_packet);
}

CObject* CPda::GetOwnerObject()
{
	return				Level().Objects.net_Find(GetOriginalOwnerID());
}
/* remove must
LPCSTR		CPda::Name				()
{
	if( !m_SpecificChracterOwner.size() )
		return inherited::Name();

	if(m_sFullName.empty())
	{
		m_sFullName.assign(inherited::Name());
		
		CSpecificCharacter spec_char;
		spec_char.Load(m_SpecificChracterOwner);
		m_sFullName += " ";
		m_sFullName += xr_string(spec_char.Name());
	}
	
	return m_sFullName.c_str();
}
*/

CInventoryOwner* CPda::GetOwner(CObject* owner)
{
	return (owner&&!owner->getDestroy()&&owner->cast_inventory_owner()) ? owner->cast_inventory_owner() : NULL;
}

void CPda::PlayScriptFunction()
{
	if(xr_strcmp(m_functor_str, ""))
	{
		luabind::functor<void> m_functor;
		R_ASSERT(ai().script_engine().functor(m_functor_str.c_str(), m_functor));
		m_functor();
	}
}
