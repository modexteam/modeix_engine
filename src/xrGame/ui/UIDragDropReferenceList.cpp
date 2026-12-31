#include "stdafx.h"
#include "UIDragDropReferenceList.h"
#include "InventoryGridLayout.h"
#include "../../xrUI/ui_base.h"
#include "UICellItem.h"
#include "UICellItemFactory.h"
#include "../../xrUI/Widgets/UIStatic.h"
#include "../Inventory.h"
#include "../InventoryOwner.h"
#include "../Actor.h"
#include "../actor_defs.h"
#include "UIInventoryUtilities.h"
#include "../../xrEngine/xr_input.h"
#include "../../xrUI/UICursor.h"
#include "UICellItemFactory.h"

CUIDragDropReferenceList::CUIDragDropReferenceList()
{
	m_singleCellReference = true;
	AddCallbackStr("cell_item_reference", WINDOW_LBUTTON_DB_CLICK, CUIWndCallback::void_function(this, &CUIDragDropReferenceList::OnItemDBClick));
}
CUIDragDropReferenceList::~CUIDragDropReferenceList()
{
}
static void FitQuickReference(CUIStatic& icon, Ivector2 cell, Ivector2 size, Ivector2 spacing, const Frect& texture)
{
    const float aspect = texture.width() / _max(1.f, texture.height()) * UI().get_current_kx();
    const auto fit = InventoryGridLayout::Fit(float(size.x), float(size.y), aspect);
    icon.SetWndSize(Fvector2().set(fit.width, fit.height));
    icon.SetWndPos(Fvector2().set(float(cell.x * (size.x + spacing.x)) + (size.x - fit.width) * .5f,
        float(cell.y * (size.y + spacing.y)) + (size.y - fit.height) * .5f));
}

void CUIDragDropReferenceList::Initialize()
{
	for(int i=0; i<m_container->CellsCapacity().x; i++)
	{
		m_references.push_back(new CUIStatic());
		Fvector2 pos = Fvector2().set((m_container->CellSize().x+m_container->CellsSpacing().x)*i,0);
		m_references.back()->SetAutoDelete(true);
		m_references.back()->SetWndPos(pos);
		m_references.back()->SetWndSize(Fvector2().set(m_container->CellSize().x, m_container->CellSize().y));
		AttachChild(m_references.back());
		m_references.back()->SetWindowName("cell_item_reference");
		Register(m_references.back());
	}
}
void CUIDragDropReferenceList::SetItem(CUICellItem* itm)
{
	inherited::SetItem(itm);
}

bool CUIDragDropReferenceList::SetItem(CUICellItem* itm, Fvector2 abs_pos)
{
	const Ivector2 dest_cell_pos = m_container->PickCell(abs_pos);

    if (!m_container->ValidCell(dest_cell_pos) || dest_cell_pos.y != 0 || dest_cell_pos.x >= int(m_references.size()))
        return false;
    if (auto* previous = GetCellAt(dest_cell_pos).m_item)
    {
        auto* detached = inherited::RemoveItem(previous, true);
        xr_delete(detached);
    }
    SetItem(itm, dest_cell_pos);
	return true;
}

void CUIDragDropReferenceList::SetItem(CUICellItem* itm, Ivector2 cell_pos)
{
	CUIStatic* ref = m_references[cell_pos.x];
	ref->SetShader(itm->GetShader());
	ref->SetTextureRect(itm->GetTextureRect());
	ref->TextureOn();
	ref->SetTextureColor(color_rgba(255,255,255,255));
	ref->SetStretchTexture(true);
    FitQuickReference(*ref, cell_pos, m_container->CellSize(), m_container->CellsSpacing(), ref->GetTextureRect());

	CUICell& C = m_container->GetCellAt(cell_pos);
	if(C.m_item!=itm)
	{
		m_container->PlaceItemAtPos(itm, cell_pos);
        FitQuickReference(*itm, cell_pos, m_container->CellSize(), m_container->CellsSpacing(), itm->GetTextureRect());
		itm->SetWindowName("cell_item");
		Register(itm);
		itm->SetOwnerList(this);
	}
}

CUICellItem* CUIDragDropReferenceList::RemoveItem(CUICellItem* itm, bool force_root)
{
	Ivector2 vec2 = m_container->GetItemPos(itm);
	if(vec2.x!=-1&&vec2.y!=-1)
	{
		u8 index = u8(vec2.x);
		xr_strcpy(ACTOR_DEFS::g_quick_use_slots[index], "");
		m_references[index]->SetTextureColor(color_rgba(255,255,255,0));
	}
	inherited::RemoveItem(itm, force_root);
	return nullptr;
}

void CUIDragDropReferenceList::LoadItemTexture(LPCSTR section, Ivector2 cell_pos)
{
	CUIStatic* ref = m_references[cell_pos.x];

	const char* icons_texture = READ_IF_EXISTS(pSettings, r_string, section, "icons_texture", nullptr);
	ref->SetShader(InventoryUtilities::GetEquipmentIconsShader(icons_texture));

	float scaleIcon = READ_IF_EXISTS(pSettings, r_float, section, "inv_scale", 1.0f);
	Frect texture_rect;
	texture_rect.x1 = pSettings->r_float(section, "inv_grid_x") * INV_GRID_WIDTH(scaleIcon);
	texture_rect.y1 = pSettings->r_float(section, "inv_grid_y") * INV_GRID_HEIGHT(scaleIcon);
	texture_rect.x2 = pSettings->r_float(section, "inv_grid_width") * INV_GRID_WIDTH(scaleIcon);
	texture_rect.y2 = pSettings->r_float(section, "inv_grid_height") * INV_GRID_HEIGHT(scaleIcon);
	texture_rect.rb.add(texture_rect.lt);
	ref->SetTextureRect(texture_rect);
	ref->TextureOn();
	ref->SetTextureColor(color_rgba(255,255,255,255));
	ref->SetStretchTexture(true);
    FitQuickReference(*ref, cell_pos, m_container->CellSize(), m_container->CellsSpacing(), ref->GetTextureRect());
}

void CUIDragDropReferenceList::ReloadReferences(CInventoryOwner* pActor)
{
	if (!pActor)
		return;

	if(m_drag_item)
		DestroyDragItem();

	m_container->ClearAll(true);
	m_selected_item	= nullptr;

	for(u8 i=0; i<m_container->CellsCapacity().x; i++)
	{
		CUIStatic* ref = m_references[i];
		LPCSTR item_name = ACTOR_DEFS::g_quick_use_slots[i];
		if (item_name && *item_name && pSettings->section_exist(item_name))
		{
			PIItem itm = pActor->inventory().GetAny(item_name);
			if(itm)
			{
				SetItem(create_cell_item(itm), Ivector2().set(i, 0));
			}
			else
			{
				LoadItemTexture(item_name, Ivector2().set(i, 0));
				ref->SetTextureColor(color_rgba(255,255,255,100));
			}
		}
		else
		{
			ref->SetTextureColor(color_rgba(255,255,255,0));
		}
	}
}

void CUIDragDropReferenceList::OnItemDBClick(CUIWindow* w, void* pData)
{
	CUIStatic* ref = w->ui_cast_static();
	ITEMS_REFERENCES_VEC_IT it = std::find(m_references.begin(), m_references.end(), ref);
	if (it != m_references.end())
	{
		u8 index = u8(it - m_references.begin());
		CObject* current_entity = Level().CurrentViewEntity();
		if (CActor* actor = current_entity != nullptr ? current_entity->cast_actor() : nullptr)
		{
			PIItem itm = actor->inventory().GetAny(ACTOR_DEFS::g_quick_use_slots[index]);
			if (itm)
			{
				if (auto* cell = GetCellAt(Ivector2().set(index, 0)).m_item)
                {
                    auto* detached = inherited::RemoveItem(cell, true);
                    xr_delete(detached);
                }
			}
		}

		xr_strcpy(ACTOR_DEFS::g_quick_use_slots[index], "");
		(*it)->SetTextureColor(color_rgba(255, 255, 255, 0));
	}
}

void CUIDragDropReferenceList::OnItemDrop(CUIWindow* w, void* pData)
{
    CUICellItem* itm = w ? w->ui_cast_cell_item() : nullptr;
    if (!itm || !itm->OwnerList() || !m_drag_item)
    {
        DestroyDragItem();
        return;
    }
	OnItemSelected(w, pData);

	if (m_f_item_drop && m_f_item_drop(itm))
	{
		DestroyDragItem();
		return;
	}

	CUIDragDropListEx* old_owner = itm->OwnerList();
	CUIDragDropListEx* new_owner = m_drag_item->BackList();
	if (old_owner && new_owner && old_owner != new_owner)
	{
		inherited::OnItemDrop(w, pData);
		return;
	}

	CObject* current_entity = Level().CurrentViewEntity();
	if (CActor* actor = current_entity != nullptr ? current_entity->cast_actor() : nullptr)
	{
		Ivector2 vec = PickCell(GetUICursor().GetCursorPosition());
		if (vec.x != -1 && vec.y != -1)
		{
			Ivector2 vec2 = m_container->GetItemPos(itm);
			if (vec2.x != -1 && vec2.y != -1)
			{
				u8 index = u8(vec2.x);
				shared_str tmp = ACTOR_DEFS::g_quick_use_slots[vec.x];
				xr_strcpy(ACTOR_DEFS::g_quick_use_slots[vec.x], ACTOR_DEFS::g_quick_use_slots[index]);
				xr_strcpy(ACTOR_DEFS::g_quick_use_slots[index], tmp.c_str());
				ReloadReferences(actor);
				return;
			}
		}
	}
	DestroyDragItem();
}
