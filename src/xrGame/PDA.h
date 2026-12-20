#pragma once

#include "../xrEngine/Feel_Touch.h"
#include "hud_item_object.h"

#include "InfoPortionDefs.h"
#include "character_info_defs.h"

#include "PdaMsg.h"

class CInventoryOwner;
class CPda;

using PDA_LIST = xr_vector<CPda*>;
using PDA_LIST_it = PDA_LIST::iterator;

class CPda :
	public CHudItemObject,
	public Feel::Touch
{
	typedef CHudItemObject inherited;
public:
											CPda					();
	virtual									~CPda					();

	virtual BOOL 							net_Spawn				(CSE_Abstract* DC);
	virtual void 							Load					(LPCSTR section);
	virtual void 							net_Destroy				();
 	virtual CHudItem* cast_hud_item() override { return m_bHudConfigured ? this : nullptr; }

	virtual bool ActivateItem() override;
	virtual void DeactivateItem() override;
	virtual void OnEvent(NET_Packet& P, u16 type) override;
	virtual void UpdateCL() override;
	virtual void OnMoveToRuck(const SInvItemPlace& prev) override;

	virtual void renderable_Render() override;
	virtual void on_renderable_Render() override;
	virtual void UpdateXForm() override;
	virtual void OnActiveItem() override;
	virtual void OnHiddenItem() override;
	virtual void OnStateSwitch(u32 S) override;
	virtual void OnAnimationEnd(u32 state) override;
 virtual void render_item_3d_ui() override;
virtual bool render_item_3d_ui_query() override;
	bool HasPdaScreen() const;
	bool CanEquipPdaScreen() const;
	bool CanRenderPdaScreen();
	void DrawPdaScreen();
	void UpdateHudAdditonal(Fmatrix& trans) override;
	void PlayPdaClick(bool pressed);

	virtual void 							OnH_A_Chield			();
	virtual void 							OnH_B_Independent		(bool just_before_destroy);

	virtual void 							shedule_Update			(u32 dt);

	virtual void 							feel_touch_new			(CObject* O);
	virtual void 							feel_touch_delete		(CObject* O);
	virtual BOOL 							feel_touch_contact		(CObject* O);


	virtual u16								GetOriginalOwnerID		() {return m_idOriginalOwner;}
	virtual CInventoryOwner*				GetOriginalOwner		();
	virtual CObject*						GetOwnerObject			();


			void							TurnOn					() {m_bTurnedOff = false;}
			void							TurnOff					() {m_bTurnedOff = true;}
	
			bool 							IsActive				() {return IsOn();}
			bool 							IsOn					() {return !m_bTurnedOff;}
			bool 							IsOff					() {return m_bTurnedOff;}


			void							ActivePDAContacts		(xr_vector<CInventoryOwner*>& res);
			CInventoryOwner*				GetOwner				(CObject* owner);
			u32								ActiveContactsNum		()							{return (u32)m_active_contacts.size();}
			xr_vector<CObject*>				ActiveContacts			()							{return m_active_contacts;}
			void							PlayScriptFunction		();
			bool							CanPlayScriptFunction	() {if(!xr_strcmp(m_functor_str, "")) return false; return true;};


	virtual void							save					(NET_Packet &output_packet);
	virtual void							load					(IReader &input_packet);

	virtual CPda* cast_pda() { return this; }

//*	virtual LPCSTR							Name					();

protected:
	void									UpdateActiveContacts	();


	xr_vector<CObject*>						m_active_contacts;
	float									m_fRadius;

	u16										m_idOriginalOwner;
	shared_str								m_SpecificChracterOwner;
	xr_string								m_sFullName;

	bool									m_bTurnedOff;
	shared_str								m_functor_str;
 bool m_bHudConfigured = false;
	bool m_screenRenderTarget = false;
	Fvector m_pdaFocusOffset{};
	float m_pdaFocusBlend = 0.f;
	u32 m_pdaFocusFrame = u32(-1);
	void PlayPdaSound(LPCSTR alias);
};
