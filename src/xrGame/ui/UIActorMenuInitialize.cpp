#include "stdafx.h"
#include "UIActorMenu.h"
#include "../../xrUI/UIXmlInit.h"
#include "../../xrUI/xrUIXmlParser.h"
#include "UICharacterInfo.h"
#include "UIDragDropListEx.h"
#include "UIDragDropReferenceList.h"
#include "UIActorStateInfo.h"
#include "UIItemInfo.h"
#include "../../xrUI/Widgets/UIFrameLineWnd.h"
#include "../../xrUI/Widgets/UIScrollView.h"
#include "UIMessageBoxEx.h"
#include "../../xrUI/Widgets/UIPropertiesBox.h"
#include "../../xrUI/Widgets/UI3tButton.h"

#include "UIInventoryUpgradeWnd.h"
#include "UIInvUpgradeInfo.h"

#include "ai_space.h"
#include "alife_simulator.h"
#include "object_broker.h"
#include "../../xrUI/Widgets/UIWndCallback.h"
#include "UIHelperGame.h"
#include "../../xrUI/Widgets/UIProgressBar.h"
#include "../../xrUI/ui_base.h"
#include "../../xrEngine/string_table.h"

CUIActorMenu::CUIActorMenu()
{
	m_currMenuMode					= mmUndefined;
	m_trade_partner_inventory_state = 0;

	LoadCallbackGlobals(m_isItemDropped, m_onItemDropped, "OnItemDropped");
	LoadCallbackGlobals(m_isCanMoveToPartner, m_onCanMoveToPartner, "OnCanMoveToPartner");
	LoadCallbackGlobals(m_isItemFocusReceive, m_onItemFocusReceive, "OnItemFocusReceive");
	LoadCallbackGlobals(m_isItemFocusLost, m_onItemFocusLost, "OnItemFocusLost");
	LoadCallbackGlobals(m_isCanTake, m_onCanTake, "OnCanTake");
	LoadCallbackGlobals(m_isCanDisassembleItem, m_onCanDisassembleItem, "OnCanDisassembleItem");
	LoadCallbackGlobals(m_isQuestionDisassembleItem, m_onQuestionDisassembleItem, "OnQuestionDisassembleItem");
	LoadCallbackGlobals(m_isEffectDisassemble, m_onEffectDisassemble, "OnEffectDisassemble");
	LoadCallbackGlobals(m_isDonateCurrentItem, m_onDonateCurrentItem, "OnDonateCurrentItem");

	LoadCallbackGlobals(m_isInvBoxCanTakeItem, m_onInvBoxCanTakeItem, "OnInvBoxCanTakeItem");		// FFx0001
	LoadCallbackGlobals(m_isInvBoxCanPlaceItem, m_onInvBoxCanPlaceItem, "OnInvBoxCanPlaceItem");	// FFx0001

	Construct						();
}

CUIActorMenu::~CUIActorMenu()
{
	CloseItemInspect();
	xr_delete(m_inspectPanel);
	xr_delete			(m_message_box_yes_no);
	xr_delete			(m_message_box_ok);
	xr_delete			(m_UIPropertiesBox);
	xr_delete			(m_hint_wnd);
	xr_delete			(m_ItemInfo);

	for (size_t i = 0; i < m_ArtefactSlotsHighlight.size(); i++)
	{
		m_ArtefactSlotsHighlight[i] = nullptr;
		m_belt_list_over[i] = nullptr;
	}

	ClearAllLists		();
}

void CUIActorMenu::Construct()
{
	CUIXml								uiXml;
	uiXml.Load							(CONFIG_PATH, UI_PATH, "actor_menu.xml");

	CUIXmlInit							xml_init;

	xml_init.InitWindow					(uiXml, "main", 0, this);
	m_hint_wnd = UIHelper::CreateHint	(uiXml, "hint_wnd");

	m_LeftBackground					= new CUIStatic();
	m_LeftBackground->SetAutoDelete		(true);
	AttachChild							(m_LeftBackground);
	xml_init.InitStatic					(uiXml, "left_background", 0, m_LeftBackground);

	if (uiXml.NavigateToNode("new_inventory_layout", 0))
    {
        m_inventoryLayout = new CUIWindow();
        m_inventoryLayout->SetAutoDelete(true);
        AttachChild(m_inventoryLayout);
        CUIXmlInit::InitWindow(uiXml, "new_inventory_layout", 0, m_inventoryLayout);
        for (LPCSTR node : {"new_inventory_layout:shell", "new_inventory_layout:bag_back", "new_inventory_layout:equipment_back", "new_inventory_layout:heading",
            "new_inventory_layout:operator_heading", "new_inventory_layout:pack_heading",
            "new_inventory_layout:belt_back", "new_inventory_layout:stats_back",
            "new_inventory_layout:power_caption",
            "new_inventory_layout:health_caption", "new_inventory_layout:gear_heading",
            "new_inventory_layout:top_rule", "new_inventory_layout:bottom_rule", "new_inventory_layout:drop_frame",
            "new_inventory_layout:pack_mark", "new_inventory_layout:pack_rule",
            "new_inventory_layout:belt_mark", "new_inventory_layout:belt_rule",
            "new_inventory_layout:equipment_mark", "new_inventory_layout:equipment_rule",
            "new_inventory_layout:gear_mark", "new_inventory_layout:gear_rule",
            "new_inventory_layout:quick_mark", "new_inventory_layout:quick_rule",
            "new_inventory_layout:belt_cell_0", "new_inventory_layout:belt_cell_1", "new_inventory_layout:belt_cell_2",
            "new_inventory_layout:belt_cell_3", "new_inventory_layout:belt_cell_4",
            "new_inventory_layout:belt_heading", "new_inventory_layout:quick_heading", "new_inventory_layout:drop_hint"})
            if (uiXml.NavigateToNode(node, 0))
            {
                auto* widget = UIHelper::CreateStatic(uiXml, node, m_inventoryLayout);
                if (const char* text = widget->GetText(); text && *text)
                    widget->SetTextST(text);
            }
        for (LPCSTR node : {"new_inventory_layout:power"})
            if (uiXml.NavigateToNode(node, 0))
                UIHelper::CreateProgressBar(uiXml, node, m_inventoryLayout);
        auto makeReadout = [&](LPCSTR path) -> CUIStatic*
        {
            if (!uiXml.NavigateToNode(path, 0)) return nullptr;
            auto* text = UIHelper::CreateStatic(uiXml, path, m_inventoryLayout);
            if (const char* id = text->GetText(); id && *id) text->SetTextST(id);
            return text;
        };
        m_healthPercent = makeReadout("new_inventory_layout:health_percent");
        m_staminaPercent = makeReadout("new_inventory_layout:stamina_percent");
        m_conceptWeight = makeReadout("new_inventory_layout:weight_readout");
        m_conceptOverweight = makeReadout("new_inventory_layout:weight_warning");
        makeReadout("new_inventory_layout:weight_heading");
        makeReadout("new_inventory_layout:protection_heading");
        makeReadout("new_inventory_layout:protection_mark");
        makeReadout("new_inventory_layout:protection_rule");
        makeReadout("new_inventory_layout:portrait_frame");
        makeReadout("new_inventory_layout:dossier_rule_1");
        makeReadout("new_inventory_layout:dossier_rule_2");
        for (LPCSTR path : {"new_inventory_layout:quick_card_0", "new_inventory_layout:quick_card_1",
                             "new_inventory_layout:quick_card_2", "new_inventory_layout:quick_card_3"})
            makeReadout(path);
        for (int index = 0; index != 4; ++index)
        {
            string64 path;
            xr_sprintf(path, "new_inventory_layout:quick_name_%d", index);
            m_conceptQuickNames[index] = makeReadout(path);
            if (m_conceptQuickNames[index]) m_conceptQuickNames[index]->SetEllipsis(1, 0);
            xr_sprintf(path, "new_inventory_layout:quick_key_%d", index);
            m_conceptQuickKeys[index] = makeReadout(path);
            if (m_conceptQuickKeys[index]) m_conceptQuickKeys[index]->SetEllipsis(1, 0);
            xr_sprintf(path, "new_inventory_layout:quick_empty_%d", index);
            m_conceptQuickEmpty[index] = makeReadout(path);
        }
        if (uiXml.NavigateToNode("new_inventory_layout:weight_meter", 0))
            m_conceptWeightBar = UIHelper::CreateProgressBar(uiXml, "new_inventory_layout:weight_meter", m_inventoryLayout);
        m_inventoryLayout->Show(false);
    }

    if (uiXml.NavigateToNode("actor_preview", 0))
	{
		m_actorPreviewPanel = new CUIStatic();
		m_actorPreviewPanel->SetAutoDelete(true);
		AttachChild(m_actorPreviewPanel);
		xml_init.InitStatic(uiXml, "actor_preview", 0, m_actorPreviewPanel);
		m_actorPreviewViewport = new CUIStatic();
		m_actorPreviewViewport->SetAutoDelete(true);
		m_actorPreviewPanel->AttachChild(m_actorPreviewViewport);
		xml_init.InitStatic(uiXml, "actor_preview:viewport", 0, m_actorPreviewViewport);
		m_actorPreviewViewport->TextureOff();
        if (uiXml.NavigateToNode("actor_preview:fallback", 0))
            m_actorPreviewFallback = UIHelper::CreateStatic(uiXml, "actor_preview:fallback", m_actorPreviewPanel);
		if (uiXml.NavigateToNode("actor_preview:orbit_hint", 0))
			UIHelper::CreateStatic(uiXml, "actor_preview:orbit_hint", m_actorPreviewPanel);
		m_actorPreviewPanel->Show(false);
	}

	m_pUpgradeWnd						= new CUIInventoryUpgradeWnd(); 
	AttachChild							(m_pUpgradeWnd);
	m_pUpgradeWnd->SetAutoDelete		(true);
	m_pUpgradeWnd->Init					();

	m_ActorCharacterInfo				= new CUICharacterInfo();
	m_ActorCharacterInfo->SetAutoDelete	(true);
	AttachChild							(m_ActorCharacterInfo);
	m_ActorCharacterInfo->InitCharacterInfo(&uiXml, "actor_ch_info");
    m_ActorCharacterInfo->ReadInventoryGeometry(uiXml, "actor_ch_info");
	m_inventoryActorCardPos = m_ActorCharacterInfo->GetWndPos();
    m_legacyActorCardPos.set(uiXml.ReadAttribFlt("actor_ch_info", 0, "other_x", m_inventoryActorCardPos.x),
        uiXml.ReadAttribFlt("actor_ch_info", 0, "other_y", m_inventoryActorCardPos.y));
    m_ActorCharacterInfo->SetWndPos(m_legacyActorCardPos);

	m_PartnerCharacterInfo				= new CUICharacterInfo();
	m_PartnerCharacterInfo->SetAutoDelete(true);
	AttachChild							(m_PartnerCharacterInfo);
	m_PartnerCharacterInfo->InitCharacterInfo( &uiXml, "partner_ch_info" );
	
	m_RightDelimiter			= UIHelper::CreateStatic(uiXml, "right_delimiter", this);

	if (uiXml.NavigateToNode("right_delimiter:trade_caption", 0))
	{
		m_ActorTradeCaption = UIHelper::CreateTextWnd(uiXml, "right_delimiter:trade_caption", m_RightDelimiter);
		m_ActorTradeCaption->AdjustWidthToText();
	}
	m_ActorTradePrice			= UIHelper::CreateTextWnd(uiXml, "right_delimiter:trade_price", m_RightDelimiter);
	m_ActorTradeWeightMax		= UIHelper::CreateTextWnd(uiXml, "right_delimiter:trade_weight_max", m_RightDelimiter);
	
	m_LeftDelimiter				= UIHelper::CreateStatic(uiXml, "left_delimiter", this);

	if (uiXml.NavigateToNode("left_delimiter:trade_caption", 0))
	{
		m_PartnerTradeCaption		= UIHelper::CreateTextWnd(uiXml, "left_delimiter:trade_caption", m_LeftDelimiter);
		m_PartnerTradeCaption->AdjustWidthToText();
	}
	m_PartnerTradePrice			= UIHelper::CreateTextWnd(uiXml, "left_delimiter:trade_price", m_LeftDelimiter);
	m_PartnerTradeWeightMax		= UIHelper::CreateTextWnd(uiXml, "left_delimiter:trade_weight_max", m_LeftDelimiter);

	m_ActorBottomInfo			= UIHelper::CreateStatic(uiXml, "actor_weight_caption", this);
	m_ActorWeight				= UIHelper::CreateTextWnd(uiXml, "actor_weight", this);
	m_ActorWeightMax			= UIHelper::CreateTextWnd(uiXml, "actor_weight_max", this);
	m_ActorBottomInfo->AdjustWidthToText();

	m_PartnerBottomInfo			= UIHelper::CreateStatic(uiXml, "partner_weight_caption", this);
	m_PartnerWeight				= UIHelper::CreateTextWnd(uiXml, "partner_weight", this);
	m_PartnerBottomInfo->AdjustWidthToText();
	m_PartnerWeight_end_x		= m_PartnerWeight->GetWndPos().x;

	if (uiXml.NavigateToNode("quick_slot_highlight"))
	{
		m_QuickSlotsHighlight[0] = UIHelper::CreateStatic(uiXml, "quick_slot_highlight", this);
		m_QuickSlotsHighlight[0]->Show(false);
	}
	for (u8 i = 0; i <= LAST_SLOT; ++i)
	{
		m_pInvList[i] = nullptr;
		m_pInvSlotHighlight[i] = nullptr;
		m_pInvSlotProgress[i] = nullptr;
	}

	XML_NODE* stored_root = uiXml.GetLocalRoot();
	XML_NODE* node = uiXml.NavigateToNode("inventory_slot_wnd", 0);
	uiXml.SetLocalRoot(node);

	const int nodes = uiXml.GetNodesNum(node, "slot");
	m_slot_count = 0;
	for (int index = 0; index < nodes; ++index)
	{
		uiXml.SetLocalRoot(node);
		const int slot = uiXml.ReadAttribInt("slot", index, "id", index + 1);
		if (slot < 1 || slot > LAST_SLOT || m_pInvList[slot])
			continue;
		const u8 i = u8(slot);
		m_slot_count = _max(m_slot_count, i);
		XML_NODE* slot_node = uiXml.NavigateToNode("slot", index);
		uiXml.SetLocalRoot(slot_node);

		if (uiXml.GetNodesNum(slot_node, "slot_dragdrop") == 0)
			continue;

        if (uiXml.NavigateToNode("slot_plate", 0))
        {
            m_slotPlates[i] = UIHelper::CreateStatic(uiXml, "slot_plate", this);
            m_slotPlates[i]->Enable(false);
            m_slotPlates[i]->Show(false);
        }
        if (uiXml.NavigateToNode("slot_label", 0))
        {
            m_slotLabels[i] = UIHelper::CreateStatic(uiXml, "slot_label", this);
            if (const char* text = m_slotLabels[i]->GetText(); text && *text)
                m_slotLabels[i]->SetTextST(text);
            m_slotLabels[i]->Enable(false);
            m_slotLabels[i]->Show(false);
        }
        const auto createDecoration = [&](LPCSTR name) -> CUIStatic*
        {
            if (!uiXml.NavigateToNode(name, 0)) return nullptr;
            auto* widget = UIHelper::CreateStatic(uiXml, name, this);
            widget->Enable(false);
            widget->Show(false);
            return widget;
        };
        m_slotEmptyIcons[i] = createDecoration("slot_empty_icon");
        m_slotItemNames[i] = createDecoration("slot_item_name");
        if (m_slotItemNames[i]) m_slotItemNames[i]->SetEllipsis(1, 0);
        m_slotConditionWarnings[i] = createDecoration("slot_condition_warning");
		m_pInvList[i] = new CUIDragDropListEx();
		AttachChild(m_pInvList[i]);
		CUIXmlInitGame::InitDragDropListEx(uiXml, "slot_dragdrop", 0, m_pInvList[i]);
        m_pInvList[i]->m_fitEquipmentIcon = uiXml.ReadAttribInt("slot_dragdrop", 0, "fit_icon", 0) != 0;
        m_pInvList[i]->m_equipmentIconWidth = uiXml.ReadAttribFlt("slot_dragdrop", 0, "inventory_icon_width", 0.f);
        m_pInvList[i]->m_fixedEquipmentSlot = true;
        if (m_slotPlates[i]) m_pInvList[i]->SetEquipmentFocusPlate(m_slotPlates[i]->GetWndRect());
        m_pInvList[i]->ReinitScroll();
		m_pInvList[i]->SetAutoDelete(true);

		BindDragDropListEvents(m_pInvList[i]);

		if (uiXml.NavigateToNode("slot_highlight"))
		{
			m_pInvSlotHighlight[i] = new CUIStatic();
			AttachChild(m_pInvSlotHighlight[i]);
			CUIXmlInit::InitStatic(uiXml, "slot_highlight", 0, m_pInvSlotHighlight[i]);
			m_pInvSlotHighlight[i]->SetAutoDelete(true);
			m_pInvSlotHighlight[i]->Show(false);
			m_pInvSlotHighlight[i]->Enable(false);
		}

		if (uiXml.GetNodesNum(slot_node, "slot_progress") == 0)
			continue;

		m_pInvSlotProgress[i] = new CUIProgressBar();
		AttachChild(m_pInvSlotProgress[i]);
		CUIXmlInit::InitProgressBar(uiXml, "slot_progress", 0, m_pInvSlotProgress[i]);
		m_pInvSlotProgress[i]->SetAutoDelete(true);
	}
	uiXml.SetLocalRoot(stored_root);

	m_pInventoryBagList			= UIHelperGame::CreateDragDropListEx(uiXml, "dragdrop_bag", this);
    m_hasConceptBagGrid = uiXml.ReadAttribInt("dragdrop_bag", 0, "concept_grid", 0) != 0;
    if (m_hasConceptBagGrid)
    {
        m_conceptBagGrid = {m_pInventoryBagList->CellSize(), m_pInventoryBagList->CellsSpacing(),
            m_pInventoryBagList->CellsCapacity(), m_pInventoryBagList->GetWndSize()};
        m_legacyBagGrid.viewport.set(uiXml.ReadAttribFlt("dragdrop_bag", 0, "other_width", m_conceptBagGrid.viewport.x),
            uiXml.ReadAttribFlt("dragdrop_bag", 0, "other_height", m_conceptBagGrid.viewport.y));
        m_legacyBagGrid.cell.set(uiXml.ReadAttribInt("dragdrop_bag", 0, "other_cell_width", m_conceptBagGrid.cell.x),
            uiXml.ReadAttribInt("dragdrop_bag", 0, "other_cell_height", m_conceptBagGrid.cell.y));
        m_legacyBagGrid.spacing.set(uiXml.ReadAttribInt("dragdrop_bag", 0, "other_cell_sp_x", 0),
            uiXml.ReadAttribInt("dragdrop_bag", 0, "other_cell_sp_y", 0));
        m_legacyBagGrid.capacity.set(uiXml.ReadAttribInt("dragdrop_bag", 0, "other_cols_num", m_conceptBagGrid.capacity.x),
            uiXml.ReadAttribInt("dragdrop_bag", 0, "other_rows_num", m_conceptBagGrid.capacity.y));
    }
    m_inventoryBagPos = m_pInventoryBagList->GetWndPos();
    m_legacyBagPos.set(uiXml.ReadAttribFlt("dragdrop_bag", 0, "other_x", m_inventoryBagPos.x),
        uiXml.ReadAttribFlt("dragdrop_bag", 0, "other_y", m_inventoryBagPos.y));
    m_pInventoryBagList->SetWndPos(m_legacyBagPos);
	m_pInventoryBeltList		= UIHelperGame::CreateDragDropListEx(uiXml, "dragdrop_belt", this);

	m_pTradeActorBagList		= UIHelperGame::CreateDragDropListEx(uiXml, "dragdrop_actor_trade_bag", this);
	m_pTradeActorList			= UIHelperGame::CreateDragDropListEx(uiXml, "dragdrop_actor_trade", this);
	m_pTradePartnerBagList		= UIHelperGame::CreateDragDropListEx(uiXml, "dragdrop_partner_bag", this);
	m_pTradePartnerList			= UIHelperGame::CreateDragDropListEx(uiXml, "dragdrop_partner_trade", this);
	m_pDeadBodyBagList			= UIHelperGame::CreateDragDropListEx(uiXml, "dragdrop_deadbody_bag", this);
	if (uiXml.NavigateToNode("dragdrop_quick_slots"))
	{
		m_pQuickSlot = UIHelperGame::CreateDragDropReferenceList(uiXml, "dragdrop_quick_slots", this);
		m_pQuickSlot->Initialize();
	}

	float dx = 0;
	float dy = 0;
	Fvector2 pos;
    if (m_QuickSlotsHighlight[0])
    {
        pos = m_QuickSlotsHighlight[0]->GetWndPos();
        dx = uiXml.ReadAttribFlt("quick_slot_highlight", 0, "dx", 0.0f);
        dy = uiXml.ReadAttribFlt("quick_slot_highlight", 0, "dy", 0.0f);

        for (u8 i = 1; i < 4; i++)
        {
            pos.x += dx;
            pos.y += dy;
            m_QuickSlotsHighlight[i] = UIHelper::CreateStatic(uiXml, "quick_slot_highlight", this);
            m_QuickSlotsHighlight[i]->SetWndPos(pos);
            m_QuickSlotsHighlight[i]->Show(false);
        }
    }

	int cols = m_pInventoryBeltList->CellsCapacity().x;
	int rows = m_pInventoryBeltList->CellsCapacity().y;

	m_ArtefactSlotsCount = cols * rows;

	m_ArtefactSlotsHighlight.resize(m_ArtefactSlotsCount, nullptr);
	m_belt_list_over.resize(m_ArtefactSlotsCount, nullptr);

	int counter = 1;

	if (m_ArtefactSlotsCount > 0 && uiXml.NavigateToNode("artefact_slot_highlight", 0))
	{
		for (u8 i = 0; i < rows; ++i)
		{
			for (u8 j = 0; j < cols; ++j)
			{
				if (i == 0 && j == 0)
				{
					m_ArtefactSlotsHighlight[0] = UIHelper::CreateStatic(uiXml, "artefact_slot_highlight", this);
					pos = m_ArtefactSlotsHighlight[0]->GetWndPos();
					m_ArtefactSlotsHighlight[0]->Show(false);
					dx = uiXml.ReadAttribFlt("artefact_slot_highlight", 0, "dx", 24.0f);
					dy = uiXml.ReadAttribFlt("artefact_slot_highlight", 0, "dy", 24.0f);
				}
				else
				{
					if (j != 0)
						pos.x += dx;

					m_ArtefactSlotsHighlight[counter] = UIHelper::CreateStatic(uiXml, "artefact_slot_highlight", this);
					m_ArtefactSlotsHighlight[counter]->SetWndPos(pos);
					m_ArtefactSlotsHighlight[counter]->Show(false);
					counter++;
				}
			}

			pos.x = m_ArtefactSlotsHighlight[0]->GetWndPos().x;
			pos.y += dy;
		}
	}

	m_pTrashList				= UIHelperGame::CreateDragDropListEx		(uiXml, "dragdrop_trash", this);
	m_pTrashList->m_f_item_drop	= CUIDragDropListEx::DRAG_CELL_EVENT	(this,&CUIActorMenu::OnItemDrop);
	m_pTrashList->m_f_drag_event= CUIDragDropListEx::DRAG_ITEM_EVENT	(this,&CUIActorMenu::OnDragItemOnTrash);

	counter = 1;

	for (u8 i = 0; i < rows; ++i)
	{
		for (u8 j = 0; j < cols; ++j)
		{
			if (i == 0 && j == 0)
			{
				m_belt_list_over[0] = UIHelper::CreateStatic(uiXml, "belt_list_over", this);
				pos = m_belt_list_over[0]->GetWndPos();
				dx = uiXml.ReadAttribFlt("belt_list_over", 0, "dx", 10.0f);
				dy = uiXml.ReadAttribFlt("belt_list_over", 0, "dy", 10.0f);
			}
			else
			{
				if (j != 0)
					pos.x += dx;

				m_belt_list_over[counter] = UIHelper::CreateStatic(uiXml, "belt_list_over", this);
				m_belt_list_over[counter]->SetWndPos(pos);
				counter++;
			}
		}

		pos.x = m_belt_list_over[0]->GetWndPos().x;
		pos.y += dy;
	}

	if (uiXml.NavigateToNode("helmet_over"))
	{
		m_HelmetOver = UIHelper::CreateStatic(uiXml, "helmet_over", this);
		m_HelmetOver->Show(false);
        m_HelmetOver->Enable(false);
	}

	m_ActorMoney	= UIHelper::CreateTextWnd(uiXml, "actor_money_static", this);
	m_inventoryActorMoneyPos = m_ActorMoney->GetWndPos();
    m_legacyActorMoneyPos.set(uiXml.ReadAttribFlt("actor_money_static", 0, "other_x", m_inventoryActorMoneyPos.x),
        uiXml.ReadAttribFlt("actor_money_static", 0, "other_y", m_inventoryActorMoneyPos.y));
    m_ActorMoney->SetWndPos(m_legacyActorMoneyPos);
	m_PartnerMoney	= UIHelper::CreateTextWnd(uiXml, "partner_money_static", this);

	if (uiXml.NavigateToNode("quick_slot1_text"))
		m_QuickSlot1	= UIHelper::CreateTextWnd(uiXml, "quick_slot1_text", this);

	if (uiXml.NavigateToNode("quick_slot2_text"))
		m_QuickSlot2	= UIHelper::CreateTextWnd(uiXml, "quick_slot2_text", this);

	if (uiXml.NavigateToNode("quick_slot3_text"))
		m_QuickSlot3	= UIHelper::CreateTextWnd(uiXml, "quick_slot3_text", this);

	if (uiXml.NavigateToNode("quick_slot4_text"))
		m_QuickSlot4	= UIHelper::CreateTextWnd(uiXml, "quick_slot4_text", this);

	if (uiXml.NavigateToNode("trade_button", 0))
		m_trade_button = UIHelper::Create3tButton(uiXml, "trade_button", this);

	if (uiXml.NavigateToNode("trade_buy_button", 0))
		m_trade_buy_button	= UIHelper::Create3tButton(uiXml, "trade_buy_button", this);

	if (uiXml.NavigateToNode("trade_sell_button", 0))
		m_trade_sell_button	= UIHelper::Create3tButton(uiXml, "trade_sell_button", this);

	m_takeall_button	= UIHelper::Create3tButton(uiXml, "takeall_button", this);

	if (uiXml.NavigateToNode("putall_button", 0))
	{
		m_putall_button = UIHelper::Create3tButton(uiXml, "putall_button", this);
	}
	
	m_exit_button		= UIHelper::Create3tButton(uiXml, "exit_button", this);
    if (uiXml.NavigateToNode("inventory_exit_button", 0))
    {
        m_conceptExitButton = UIHelper::Create3tButton(uiXml, "inventory_exit_button", this);
        m_conceptExitButton->Show(false);
    }
    m_hasInventoryFooter = uiXml.NavigateToNode("inventory_footer", 0) != nullptr;
    m_defaultExitPos = m_exit_button->GetWndPos();
    m_defaultWeightMaxPos = m_ActorWeightMax->GetWndPos();
    if (m_hasInventoryFooter)
    {
        m_inventoryExitPos.set(uiXml.ReadAttribFlt("inventory_footer", 0, "exit_x", m_defaultExitPos.x),
            uiXml.ReadAttribFlt("inventory_footer", 0, "exit_y", m_defaultExitPos.y));
        m_inventoryWeightMaxPos.set(uiXml.ReadAttribFlt("inventory_footer", 0, "weight_max_x", m_defaultWeightMaxPos.x),
            uiXml.ReadAttribFlt("inventory_footer", 0, "weight_y", m_defaultWeightMaxPos.y));
    }
    m_autoPositionExit = uiXml.ReadAttribInt("exit_button", 0, "auto_position", 1) != 0;

	if (uiXml.NavigateToNode("clock_value", 0))
	m_clock_value						= UIHelper::CreateStatic(uiXml, "clock_value", this);

/*
	m_pDeadBodyBagList					= new CUIDragDropListEx(); 
	AttachChild							(m_pDeadBodyBagList);
	m_pDeadBodyBagList->SetAutoDelete	(true);
	xml_init.InitDragDropListEx			(uiXml, "dragdrop_deadbody_bag", 0, m_pDeadBodyBagList);
*/
	m_ActorStateInfo					= new ui_actor_state_wnd();
	m_ActorStateInfo->init_from_xml		(uiXml, "actor_state_info");
	m_inventoryActorStatePos = m_ActorStateInfo->GetWndPos();
    m_legacyActorStatePos.set(uiXml.ReadAttribFlt("actor_state_info", 0, "other_x", m_inventoryActorStatePos.x),
        uiXml.ReadAttribFlt("actor_state_info", 0, "other_y", m_inventoryActorStatePos.y));
    m_ActorStateInfo->SetWndPos(m_legacyActorStatePos);
	m_ActorStateInfo->SetAutoDelete		(true);
	AttachChild							(m_ActorStateInfo); 

	stored_root							= uiXml.GetLocalRoot	();
	uiXml.SetLocalRoot					(uiXml.NavigateToNode	("action_sounds",0));
	::Sound->create						(sounds[eSndOpen],		uiXml.Read("snd_open",			0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eSndClose],		uiXml.Read("snd_close",			0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eItemToSlot],	uiXml.Read("snd_item_to_slot",	0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eItemToBelt],	uiXml.Read("snd_item_to_belt",	0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eItemToRuck],	uiXml.Read("snd_item_to_ruck",	0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eProperties],	uiXml.Read("snd_properties",	0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eDropItem],		uiXml.Read("snd_drop_item",		0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eAttachAddon],	uiXml.Read("snd_attach_addon",	0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eDetachAddon],	uiXml.Read("snd_detach_addon",	0,	nullptr),st_Effect,sg_SourceType);
	::Sound->create						(sounds[eItemUse],		uiXml.Read("snd_item_use",		0,	nullptr),st_Effect,sg_SourceType);
	uiXml.SetLocalRoot					(stored_root);

	m_ItemInfo							= new CUIItemInfo();
//-	m_ItemInfo->SetAutoDelete			(true);
//-	AttachChild							(m_ItemInfo);
	m_ItemInfo->InitItemInfo			("actor_menu_item.xml");

	m_upgrade_info						= nullptr;
	if ( ai().get_alife() )
	{
		m_upgrade_info						= new UIInvUpgradeInfo();
		m_upgrade_info->SetAutoDelete		(true);
		AttachChild							(m_upgrade_info);
		m_upgrade_info->init_from_xml		("actor_menu_item.xml");
	}

	m_message_box_yes_no				= new CUIMessageBoxEx();	
	m_message_box_yes_no->InitMessageBox( "message_box_yes_no" );
	m_message_box_yes_no->SetAutoDelete	(true);
	m_message_box_yes_no->SetText		( "" );

	m_message_box_ok					= new CUIMessageBoxEx();	
	m_message_box_ok->InitMessageBox	( "message_box_ok" );
	m_message_box_ok->SetAutoDelete		(true);
	m_message_box_ok->SetText			( "" );

	m_UIPropertiesBox					= new CUIPropertiesBox();
	m_UIPropertiesBox->InitPropertiesBox(Fvector2().set(0,0),Fvector2().set(300,300));
	AttachChild							(m_UIPropertiesBox);
	m_UIPropertiesBox->Hide				();
	m_UIPropertiesBox->SetWindowName	( "property_box" );

	InitCallbacks						();

	BindDragDropListEvents(m_pInventoryBeltList);
	BindDragDropListEvents(m_pInventoryBagList);
	BindDragDropListEvents(m_pTradeActorBagList);
	BindDragDropListEvents(m_pTradeActorList);
	BindDragDropListEvents(m_pTradePartnerBagList);
	BindDragDropListEvents(m_pTradePartnerList);
	BindDragDropListEvents(m_pDeadBodyBagList);
	m_inventoryQuickShift = uiXml.ReadAttribFlt("dragdrop_quick_slots", 0, "inventory_dx", 0.f);
	SetInventoryQuickLayout(false);
	if (m_pQuickSlot)
	BindDragDropListEvents(m_pQuickSlot);

	m_allowed_drops[iTrashSlot].push_back(iActorBag);
	m_allowed_drops[iTrashSlot].push_back(iActorSlot);
	m_allowed_drops[iTrashSlot].push_back(iActorBelt);
	m_allowed_drops[iTrashSlot].push_back(iQuickSlot);

	m_allowed_drops[iActorSlot].push_back(iActorBag);
	m_allowed_drops[iActorSlot].push_back(iActorSlot);
	m_allowed_drops[iActorSlot].push_back(iActorTrade);
	m_allowed_drops[iActorSlot].push_back(iDeadBodyBag);

	m_allowed_drops[iActorBag].push_back(iActorSlot);
	m_allowed_drops[iActorBag].push_back(iActorBelt);
	m_allowed_drops[iActorBag].push_back(iActorTrade);
	m_allowed_drops[iActorBag].push_back(iDeadBodyBag);
	m_allowed_drops[iActorBag].push_back(iActorBag);
	m_allowed_drops[iActorBag].push_back(iQuickSlot);
	
	m_allowed_drops[iActorBelt].push_back(iActorBag);
	m_allowed_drops[iActorBelt].push_back(iActorTrade);
	m_allowed_drops[iActorBelt].push_back(iDeadBodyBag);
	m_allowed_drops[iActorBelt].push_back(iActorBelt);

	m_allowed_drops[iActorTrade].push_back(iActorSlot);
	m_allowed_drops[iActorTrade].push_back(iActorBag);
	m_allowed_drops[iActorTrade].push_back(iActorBelt);
	m_allowed_drops[iActorTrade].push_back(iActorTrade);
	m_allowed_drops[iActorTrade].push_back(iQuickSlot);

	m_allowed_drops[iPartnerTradeBag].push_back(iPartnerTrade);
	m_allowed_drops[iPartnerTradeBag].push_back(iPartnerTradeBag);
	m_allowed_drops[iPartnerTrade].push_back(iPartnerTradeBag);
	m_allowed_drops[iPartnerTrade].push_back(iPartnerTrade);

	m_allowed_drops[iDeadBodyBag].push_back(iActorSlot);
	m_allowed_drops[iDeadBodyBag].push_back(iActorBag);
	m_allowed_drops[iDeadBodyBag].push_back(iActorBelt);
	m_allowed_drops[iDeadBodyBag].push_back(iDeadBodyBag);

	m_allowed_drops[iQuickSlot].push_back(iActorBag);
	m_allowed_drops[iQuickSlot].push_back(iActorTrade);

	m_upgrade_selected				= nullptr;
	SetCurrentItem					(nullptr);
	SetActor						(nullptr);
	SetPartner						(nullptr);
	SetInvBox						(nullptr);

	m_actor_trade					= nullptr;
	m_partner_trade					= nullptr;
	m_repair_mode					= 0;
	m_item_info_view				= false;
	m_highlight_clear				= true;

	DeInitInventoryMode				();
	DeInitTradeMode					();
	DeInitUpgradeMode				();
	DeInitDeadBodySearchMode		();
}

void CUIActorMenu::BindDragDropListEvents(CUIDragDropListEx* lst)
{
	if (lst == nullptr)
		return;

	lst->m_f_item_drop				= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemDrop);
	lst->m_f_item_start_drag		= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemStartDrag);
	lst->m_f_item_db_click			= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemDbClick);
	lst->m_f_item_selected			= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemSelected);
	lst->m_f_item_rbutton_click		= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemRButtonClick);
	lst->m_f_item_focus_received	= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemFocusReceive);
	lst->m_f_item_focus_lost		= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemFocusLost);
	lst->m_f_item_focused_update	= CUIDragDropListEx::DRAG_CELL_EVENT(this,&CUIActorMenu::OnItemFocusedUpdate);
}

void CUIActorMenu::InitCallbacks()
{
	if (m_trade_button)
		Register(m_trade_button);
	if (m_trade_buy_button)
		Register						(m_trade_buy_button);
	if (m_trade_sell_button)
		Register						(m_trade_sell_button);
	Register						(m_takeall_button);

	if (m_putall_button != nullptr)
	{
		Register(m_putall_button);
	}

	Register						(m_exit_button);
    if (m_conceptExitButton) Register(m_conceptExitButton);
	Register						(m_UIPropertiesBox);
	VERIFY							(m_pUpgradeWnd);
	Register						(m_pUpgradeWnd->m_btn_repair);
	if (m_pUpgradeWnd->m_btn_disassemble != nullptr)
	{
		Register(m_pUpgradeWnd->m_btn_disassemble);
	}

	if (m_trade_button)
	{
		AddCallback(m_trade_button, BUTTON_CLICKED,
			CUIWndCallback::void_function(this, &CUIActorMenu::OnBtnPerformTrade));
	}
	if (m_trade_buy_button)
		AddCallback(m_trade_buy_button,BUTTON_CLICKED,   CUIWndCallback::void_function(this, &CUIActorMenu::OnBtnPerformTradeBuy));
	if (m_trade_sell_button)
		AddCallback(m_trade_sell_button,BUTTON_CLICKED,   CUIWndCallback::void_function(this, &CUIActorMenu::OnBtnPerformTradeSell));
	AddCallback(m_takeall_button,  BUTTON_CLICKED,   CUIWndCallback::void_function(this, &CUIActorMenu::TakeAllFromPartner));

	if (m_putall_button != nullptr)
	{
		AddCallback(m_putall_button, BUTTON_CLICKED, CUIWndCallback::void_function(this, &CUIActorMenu::PutAllToPartner));
	}

	AddCallback(m_exit_button,     BUTTON_CLICKED,   CUIWndCallback::void_function(this, &CUIActorMenu::OnBtnExitClicked));
    if (m_conceptExitButton)
        AddCallback(m_conceptExitButton, BUTTON_CLICKED, CUIWndCallback::void_function(this, &CUIActorMenu::OnBtnExitClicked));
	AddCallback(m_UIPropertiesBox, PROPERTY_CLICKED, CUIWndCallback::void_function(this, &CUIActorMenu::ProcessPropertiesBoxClicked));
	AddCallback(m_pUpgradeWnd->m_btn_repair, BUTTON_CLICKED,   CUIWndCallback::void_function(this, &CUIActorMenu::TryRepairItem));
	if (m_pUpgradeWnd->m_btn_disassemble != nullptr)
	{
		AddCallback(m_pUpgradeWnd->m_btn_disassemble, BUTTON_CLICKED,   CUIWndCallback::void_function(this, &CUIActorMenu::TryDisassembleItem));

	}
}

void CUIActorMenu::UpdateButtonsLayout()
{
    if (m_conceptExitButton)
    {
        const bool inventory = GetMenuMode() == mmInventory;
        m_conceptExitButton->Show(inventory);
        m_exit_button->Show(!inventory);
    }
    if (m_hasInventoryFooter)
        m_exit_button->SetWndPos(!m_conceptExitButton && GetMenuMode() == mmInventory ? m_inventoryExitPos : m_defaultExitPos);
    if (m_autoPositionExit && m_trade_button && !(m_hasInventoryFooter && GetMenuMode() == mmInventory))
	{
		Fvector2 btn_exit_pos;
		if (m_trade_button->IsShown() || m_takeall_button->IsShown())
		{
			btn_exit_pos = m_trade_button->GetWndPos();
			btn_exit_pos.x += m_trade_button->GetWndSize().x;
		}
		else
		{
			btn_exit_pos = m_trade_button->GetWndPos();
			btn_exit_pos.x += m_trade_button->GetWndSize().x / 2.0f;
		}

		m_exit_button->SetWndPos(btn_exit_pos);
	}

    const LPCSTR hotkeys[] = {"quick_use_str_1", "quick_use_str_2", "quick_use_str_3", "quick_use_str_4"};
    CUITextWnd* legacyKeys[] = {m_QuickSlot1, m_QuickSlot2, m_QuickSlot3, m_QuickSlot4};
    for (int index = 0; index != 4; ++index)
    {
        if (m_conceptQuickKeys[index]) m_conceptQuickKeys[index]->SetTextST(hotkeys[index]);
        if (legacyKeys[index] && m_conceptQuickKeys[index])
            legacyKeys[index]->Show(GetMenuMode() != mmInventory);
    }
	string32 tmp{};
	LPCSTR str = g_pStringTable->translate("quick_use_str_1").c_str();
	strncpy_s(tmp, sizeof(tmp), str, 3);
	if(tmp[2]==',')
		tmp[1] = '\0';
	if (m_QuickSlot1)
		m_QuickSlot1->SetTextST(tmp);

	str = g_pStringTable->translate("quick_use_str_2").c_str();
	strncpy_s(tmp, sizeof(tmp), str, 3);
	if(tmp[2]==',')
		tmp[1] = '\0';
	if (m_QuickSlot2)
		m_QuickSlot2->SetTextST(tmp);

	str = g_pStringTable->translate("quick_use_str_3").c_str();
	strncpy_s(tmp, sizeof(tmp), str, 3);
	if(tmp[2]==',')
		tmp[1] = '\0';
	if (m_QuickSlot3)
		m_QuickSlot3->SetTextST(tmp);

	str = g_pStringTable->translate("quick_use_str_4").c_str();
	strncpy_s(tmp, sizeof(tmp), str, 3);
	if(tmp[2]==',')
		tmp[1] = '\0';
	if (m_QuickSlot4)
		m_QuickSlot4->SetTextST(tmp);

	UpdateConditionProgressBars		();
}
void CUIActorMenu::InitItemInspect()
{
    CUIXml xml;
    xml.Load(CONFIG_PATH, UI_PATH, "item_inspect.xml");
    CUIXmlInit init;
    m_inspectPanel = new CUIStatic();
    init.InitStatic(xml, "panel", 0, m_inspectPanel);
    const auto makeStatic = [&](LPCSTR path)
    {
        auto* item = new CUIStatic();
        item->SetAutoDelete(true);
        m_inspectPanel->AttachChild(item);
        init.InitStatic(xml, path, 0, item);
        return item;
    };
    m_inspectViewport = makeStatic("viewport");
    m_inspectViewport->TextureOff();
    makeStatic("top_bar");
    m_inspectTitle = makeStatic("title");
    m_inspectTitle->SetEllipsis(1, 0);
    m_inspectClose = makeStatic("close");
    m_inspectClose->SetTextST("ui_inv_inspect_close");
    makeStatic("controls")->SetTextST("ui_inv_inspect_controls");
    m_inspectDrawer = makeStatic("drawer");
    m_inspectToggle = makeStatic("description_toggle");
    m_inspectDescription = new CUIScrollView();
    m_inspectDescription->SetAutoDelete(true);
    m_inspectPanel->AttachChild(m_inspectDescription);
    init.InitScrollView(xml, "description", 0, m_inspectDescription);
    init.InitFont(xml, "description:font", 0, m_inspectTextColor, m_inspectFont);
}
