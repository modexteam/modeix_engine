#include "stdafx.h"
#include "UIDragDropListEx.h"
#include "InventoryGridLayout.h"
#include "../../xrUI/Widgets/UIScrollBar.h"
#include "object_broker.h"
#include "UICellItem.h"
#include "../../xrUI/UICursor.h"
#include "../Inventory.h"


CUIDragItem* CUIDragDropListEx::m_drag_item = nullptr;

namespace
{
// Horizontal UV span for one cell when inventory grid is disabled (must match GetTexUVLT sliding room).
constexpr float kInventoryCellUSpanGridDisabled = 0.23f;
}

void CUICell::Clear()
{
	m_bMainItem = false;
	if(m_item)	m_item->SetOwnerList(nullptr);
	m_item		= nullptr; 
}

CUIDragDropListEx::CUIDragDropListEx()
{
	m_flags.zero				();
	m_container					= new CUICellContainer(this);
	m_vScrollBar				= new CUIScrollBar();
	m_vScrollBar->SetAutoDelete	(true);
	m_selected_item				= nullptr;
	m_bConditionProgBarVisible	= false;

	SetCellSize					(Ivector2().set(50,50));
	SetCellsCapacity			(Ivector2().set(0,0));

	AttachChild					(m_container);
	AttachChild					(m_vScrollBar);

	m_vScrollBar->SetWindowName	("scroll_v");
	Register					(m_vScrollBar);
	AddCallbackStr				("scroll_v",	SCROLLBAR_VSCROLL,				CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnScrollV)		);
	AddCallbackStr				("cell_item",	DRAG_DROP_ITEM_DRAG,			CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemStartDragging)	);
	AddCallbackStr				("cell_item",	DRAG_DROP_ITEM_DROP,			CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemDrop)			);
	AddCallbackStr				("cell_item",	DRAG_DROP_ITEM_SELECTED,		CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemSelected)			);
	AddCallbackStr				("cell_item",	DRAG_DROP_ITEM_LBUTTON_CLICK,	CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemLButtonClick)			);
	AddCallbackStr				("cell_item",	DRAG_DROP_ITEM_RBUTTON_CLICK,	CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemRButtonClick)			);
	AddCallbackStr				("cell_item",	DRAG_DROP_ITEM_DB_CLICK,		CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemDBClick)			);
	AddCallbackStr				("cell_item",	DRAG_DROP_ITEM_FOCUSED_UPDATE,	CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemFocusedUpdate)			);
	AddCallbackStr				("cell_item",	WINDOW_FOCUS_RECEIVED,			CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemFocusReceived)			);
	AddCallbackStr				("cell_item",	WINDOW_FOCUS_LOST,				CUIWndCallback::void_function		(this, &CUIDragDropListEx::OnItemFocusLost)			);

	back_color = 0xFFFFFFFF;
}

CUIDragDropListEx::~CUIDragDropListEx()
{
	DestroyDragItem		();

	delete_data					(m_container);
}

void CUIDragDropListEx::SetListViewport(Fvector2 size)
{
    SetWndSize(size);
    const auto scrollPos = m_vScrollBar->GetWndPos();
    m_vScrollBar->SetWndPos(Fvector2().set(size.x - m_vScrollBar->GetWidth(), scrollPos.y));
    ReinitScroll();
}

void CUIDragDropListEx::UseConceptGrid(bool enable)
{
    if (m_conceptGrid == enable) return;
    m_conceptGrid = enable;
    const bool disabled = !enable && EngineExternal()[EEngineExternalUI::DisableInventoryGrid];
    m_container->m_isInventoryGridDisabled = disabled;
    m_container->hShader->create("hud\\fog_of_war", enable ? "ui\\modeix_inventory_grid" :
        disabled ? "ui\\ui_grid_alt" : "ui\\ui_grid");
}

void CUIDragDropListEx::SetAutoGrow(bool b)						
{
	m_flags.set(flAutoGrow,b);
}
bool CUIDragDropListEx::IsAutoGrow()								
{
	return !!m_flags.test(flAutoGrow);
}
void CUIDragDropListEx::SetGrouping(bool b)						
{
	m_flags.set(flGroupSimilar,b);
}
bool CUIDragDropListEx::IsGrouping()
{
	return !!m_flags.test(flGroupSimilar);
}
void CUIDragDropListEx::SetCustomPlacement(bool b)
{
	m_flags.set(flCustomPlacement,b);
}

bool CUIDragDropListEx::GetCustomPlacement()
{
	return !!m_flags.test(flCustomPlacement);
}
void CUIDragDropListEx::SetVerticalPlacement(bool b)
{
	m_flags.set(flVerticalPlacement,b);
}

void CUIDragDropListEx::SetAlwaysShowScroll(bool b)
{
	m_flags.set(flAlwaysShowScroll,b);
}

bool CUIDragDropListEx::GetVerticalPlacement()
{
	return !!m_flags.test(flVerticalPlacement);
}

void CUIDragDropListEx::SetVirtualCells(bool b)
{
	m_flags.set(flVirtualCells,b);
}

bool CUIDragDropListEx::GetVirtualCells()
{
	return !!m_flags.test(flVirtualCells);
}

void CUIDragDropListEx::SendMessage(CUIWindow* pWnd, s16 msg, void* pData)
{
	CUIWndCallback::OnEvent(pWnd, msg, pData);
}

void CUIDragDropListEx::InitDragDropList(Fvector2 pos, Fvector2 size)
{
	inherited::SetWndPos				(pos);
	inherited::SetWndSize				(size);
	m_vScrollBar->InitScrollBar			(Fvector2().set(size.x, 0.0f), size.y, false);
	m_vScrollBar->SetWndPos				(Fvector2().set(m_vScrollBar->GetWndPos().x - m_vScrollBar->GetWidth(), m_vScrollBar->GetWndPos().y));
}

void CUIDragDropListEx::OnScrollV(CUIWindow* w, void* pData)
{
	m_container->SetWndPos		(Fvector2().set(m_container->GetWndPos().x, float(-m_vScrollBar->GetScrollPos())));
}

void CUIDragDropListEx::CreateDragItem(CUICellItem* itm)
{
	R_ASSERT							(!m_drag_item);
	m_drag_item							= itm->CreateDragItem();

	if ( m_drag_item )
	{
		GetParent()->SetCapture			(m_drag_item, true);
	}
}

void CUIDragDropListEx::DestroyDragItem()
{
	if(m_selected_item && m_drag_item && m_drag_item->ParentItem()==m_selected_item)
	{
		VERIFY(GetParent()->GetMouseCapturer()==m_drag_item);
		GetParent()->SetCapture				(nullptr, false);

		delete_data							(m_drag_item);
	}
}

Fvector2 CUIDragDropListEx::GetDragItemPosition()
{
	return m_drag_item->GetPosition();
}

void CUIDragDropListEx::OnDragEvent(CUIDragItem* drag_item, bool b_receive)
{
	if (m_f_drag_event)
	{
		m_f_drag_event(drag_item, b_receive);
	}
}

void CUIDragDropListEx::OnItemStartDragging(CUIWindow* w, void* pData)
{
	OnItemSelected(w, pData);
	CUICellItem* itm = w->ui_cast_cell_item();

	if (itm != m_selected_item)
	{
		return;
	}

	if (m_f_item_start_drag && m_f_item_start_drag(itm))
	{
		return;
	}

	CreateDragItem(itm);
}

void CUIDragDropListEx::OnItemDrop(CUIWindow* w, void* pData)
{
	OnItemSelected(w, pData);
	CUICellItem* itm = w->ui_cast_cell_item();
	VERIFY(itm->OwnerList() == itm->OwnerList());

	if (m_f_item_drop && m_f_item_drop(itm))
	{
		DestroyDragItem();
		return;
	}

	CUIDragDropListEx* old_owner = itm->OwnerList();
	CUIDragDropListEx* new_owner = m_drag_item->BackList();

	bool b = (old_owner == new_owner) && !GetCustomPlacement();

	if (old_owner && new_owner && !b)
	{
		CUICellItem* i = old_owner->RemoveItem(itm, (old_owner == new_owner));
		while (i->ChildsCount())
		{
			CUICellItem* _chld = i->PopChild(nullptr);
			new_owner->SetItem(_chld, old_owner->GetDragItemPosition());
		}

		new_owner->SetItem(i, old_owner->GetDragItemPosition());
	}

	DestroyDragItem();
}

void CUIDragDropListEx::OnItemDBClick(CUIWindow* w, void* pData)
{
	OnItemSelected(w, pData);
	CUICellItem* itm = w->ui_cast_cell_item();

	if (m_f_item_db_click && m_f_item_db_click(itm))
	{
		DestroyDragItem();
		return;
	}

	CUIDragDropListEx* old_owner = itm->OwnerList();
	VERIFY(m_drag_item == nullptr);
	VERIFY(old_owner == this);

	if (old_owner && old_owner->GetCustomPlacement())
	{
		CUICellItem* i = old_owner->RemoveItem(itm, true);
		old_owner->SetItem(i);
	}

	DestroyDragItem();
}

void CUIDragDropListEx::OnItemSelected(CUIWindow* w, void* pData)
{
	m_selected_item = w->ui_cast_cell_item();
	VERIFY(m_selected_item);

	if (m_f_item_selected)
	{
		m_f_item_selected(m_selected_item);
	}
}

void  CUIDragDropListEx::OnItemFocusReceived(CUIWindow* w, void* pData)
{
	if (m_f_item_focus_received)
	{
		CUICellItem* itm = w->ui_cast_cell_item();
		m_f_item_focus_received(itm);
	}
}

void  CUIDragDropListEx::OnItemFocusLost(CUIWindow* w, void* pData)
{
	if (m_f_item_focus_lost)
	{
		CUICellItem* itm = w->ui_cast_cell_item();
		m_f_item_focus_lost(itm);
	}
}

void  CUIDragDropListEx::OnItemFocusedUpdate(CUIWindow* w, void* pData)
{
	if (m_f_item_focused_update)
	{
		CUICellItem* itm = w->ui_cast_cell_item();
		m_f_item_focused_update(itm);
	}
}

void CUIDragDropListEx::OnItemRButtonClick(CUIWindow* w, void* pData)
{
	CUICellItem* itm = w->ui_cast_cell_item();
	if (m_f_item_rbutton_click)
	{
		m_f_item_rbutton_click(itm);
	}
}

void CUIDragDropListEx::OnItemLButtonClick(CUIWindow* w, void* pData)
{
	CUICellItem* itm = w->ui_cast_cell_item();
	if (m_f_item_lbutton_click)
	{
		m_f_item_lbutton_click(itm);
	}
}

void CUIDragDropListEx::SetEquipmentFocusPlate(const Frect& plate)
{
    const auto pos = GetWndPos();
    m_equipmentFocusPlate.set(plate.x1 - pos.x, plate.y1 - pos.y, plate.x2 - pos.x, plate.y2 - pos.y);
    m_hasEquipmentFocusPlate = true;
}

void CUIDragDropListEx::GetEquipmentFocusPlate(Frect& plate)
{
    if (!m_hasEquipmentFocusPlate)
    {
        GetClientArea(plate);
        return;
    }
    Fvector2 origin;
    GetAbsolutePos(origin);
    plate.set(origin.x + m_equipmentFocusPlate.x1, origin.y + m_equipmentFocusPlate.y1,
        origin.x + m_equipmentFocusPlate.x2, origin.y + m_equipmentFocusPlate.y2);
}

void CUIDragDropListEx::GetClientArea(Frect& r)
{
	GetAbsoluteRect				(r);
	if(m_vScrollBar->GetVisible() || m_flags.test(flAlwaysShowScroll))
		r.x2 -= m_vScrollBar->GetWidth	();
}

// FFx0001
void CUIDragDropListEx::ClearAll(bool bDestroy, xr_vector<u16> IgnoredItemsIds)
{
	DestroyDragItem			();
	m_container->ClearAll	(bDestroy, IgnoredItemsIds); // FFx0001
	m_selected_item			= nullptr;
    // Take-all may leave script-protected cells at their current coordinates.
    // Resizing to the original capacity would invalidate those occupied cells.
    if (!ItemsCount())
    {
        m_container->SetWndPos(Fvector2().set(0, 0));
        ResetCellsCapacity();
    }
}

void CUIDragDropListEx::Compact()
{
    xrCriticalSectionGuard guard(m_container->csUi);
    struct Entry { CUICellItem* item; Ivector2 originalPosition; };
    xr_vector<Entry> entries;
    for (auto* child : m_container->GetChildWndList())
    {
        if (auto* item = child->ui_cast_cell_item())
            entries.push_back({item, m_container->GetItemPos(item)});
    }
    for (auto& entry : entries) m_container->RemoveItem(entry.item, true);

    const auto place = [this](CUICellItem* item, Ivector2 position)
    {
        m_container->PlaceItemAtPos(item, position);
        item->SetOwnerList(this);
    };
    size_t placed = 0;
    for (auto& entry : entries)
    {
        const auto& size = entry.item->GetGridSize();
        if (!m_container->HasFreeSpace(size)) break;
        place(entry.item, m_container->FindFreeCell(size));
        ++placed;
    }
    // A different packing order may not fit in the current capacity. Restore
    // the previous layout without detaching the children of any stack.
    if (placed != entries.size())
    {
        for (size_t i = 0; i < placed; ++i) m_container->RemoveItem(entries[i].item, true);
        for (auto& entry : entries) place(entry.item, entry.originalPosition);
    }
}

void CUIDragDropListEx::Draw()
{
	inherited::Draw				();

	if(0 && bDebug){
		CGameFont* F		= UI().Font().pFontDI;
		F->SetAligment		(CGameFont::alCenter);
		F->SetHeight		(0.02f);
		F->OutSetI			(0.f,-0.5f);
		F->SetColor			(0xffffffff);
		Ivector2			pt = m_container->PickCell(GetUICursor().GetCursorPosition());
		F->OutNext			("%d-%d",pt.x, pt.y);
	};

}

void CUIDragDropListEx::Update()
{
	inherited::Update			();

	if( m_drag_item ){
		Frect	wndRect;
		GetAbsoluteRect(wndRect);
		Fvector2 cp			= GetUICursor().GetCursorPosition();
		if(wndRect.in(cp)){
			if(nullptr==m_drag_item->BackList())
				m_drag_item->SetBackList(this);
		}else
			if( this==m_drag_item->BackList() )
				m_drag_item->SetBackList(nullptr);
	}
}

void CUIDragDropListEx::ReinitScroll()
{
    if (m_fixedEquipmentSlot)
    {
        m_vScrollBar->SetRange(0, 0);
        m_vScrollBar->SetScrollPos(0);
        m_vScrollBar->Show(false);
        m_container->SetWndPos(Fvector2().set(0, 0));
        return;
    }
		float h1 = m_container->GetWndSize().y;
		float h2 = GetWndSize().y;
		VERIFY						(_valid(h1));
		VERIFY						(_valid(h2));
		float dh = h1-h2;
		m_vScrollBar->Show			( (dh > 0) || m_flags.test(flAlwaysShowScroll) );
		m_vScrollBar->Enable		( (dh > 0) || m_flags.test(flAlwaysShowScroll) );

		if ( dh < 0 )
		{
//			dh = 0;
			m_vScrollBar->SetRange	(0, 0);
		}
		else
		{
			m_vScrollBar->SetRange	(0, iFloor(dh));
		}
		m_vScrollBar->SetScrollPos	(0);
		m_vScrollBar->SetStepSize	(CellSize().y/3);
		m_vScrollBar->SetPageSize	( 1/*CellSize().y*/ );
		m_vScrollBar->SetWndSize({ m_vScrollBar->GetWndSize().x, h2 });
		m_container->SetWndPos		(Fvector2().set(0,0));
}

bool CUIDragDropListEx::OnMouseAction(float x, float y, EUIMessages mouse_action)
{
	bool b = inherited::OnMouseAction		(x,y,mouse_action);

	if(!m_fixedEquipmentSlot && m_vScrollBar->IsShown())
	{
		switch(mouse_action){
		case WINDOW_MOUSE_WHEEL_DOWN:
			for( u8 i = 0; i < 4; ++i )		{	m_vScrollBar->TryScrollInc();	}
			return true;
			break;

		case WINDOW_MOUSE_WHEEL_UP:
			for( u8 i = 0; i < 4; ++i )		{	m_vScrollBar->TryScrollDec();	}
			return true;
			break;
		}
	}
	return b;
}

const Ivector2& CUIDragDropListEx::CellsCapacity()
{
	return m_container->CellsCapacity();
}

void CUIDragDropListEx::SetCellsCapacity(const Ivector2 c)
{
	m_container->SetCellsCapacity(c);
}

const Ivector2& CUIDragDropListEx::CellSize()
{
	return m_container->CellSize();
}
const Ivector2& CUIDragDropListEx::CellsSpacing()
{
	return m_container->CellsSpacing();
}

void CUIDragDropListEx::SetCellSize(const Ivector2 new_sz)			
{
	m_container->SetCellSize(new_sz);
}

void CUIDragDropListEx::SetCellsSpacing(const Ivector2& new_sz)
{
	m_container->SetCellsSpacing(new_sz);
}

int CUIDragDropListEx::ScrollPos()
{
	return m_vScrollBar->GetScrollPos();
}

void CUIDragDropListEx::SetItem(CUICellItem* itm) //auto
{
	if(m_container->AddSimilar(itm)){
		return;
	}

	Ivector2 dest_cell_pos =	m_container->FindFreeCell(itm->GetGridSize());

	SetItem						(itm,dest_cell_pos);
}

bool CUIDragDropListEx::SetItem(CUICellItem* itm, Fvector2 abs_pos) // start at cursor pos
{
	if (m_container->AddSimilar(itm))
		return true;

	const Ivector2 dest_cell_pos = m_container->PickCell(abs_pos);

	if (m_container->ValidCell(dest_cell_pos) && m_container->IsRoomFree(dest_cell_pos, itm->GetGridSize()))
		SetItem(itm, dest_cell_pos);
	else
		SetItem(itm);

	return true;
}

void CUIDragDropListEx::SetItem(CUICellItem* itm, Ivector2 cell_pos) // start at cell
{
	if(m_container->AddSimilar(itm))	return;
	R_ASSERT						(m_container->IsRoomFree(cell_pos, itm->GetGridSize()));

	m_container->PlaceItemAtPos	(itm, cell_pos);

	itm->SetWindowName			("cell_item");
	Register					(itm);
	itm->SetOwnerList			(this);
}
bool CUIDragDropListEx::CanSetItem(CUICellItem* itm){
	if (m_container->HasFreeSpace(itm->GetGridSize()))
		return true;
	Compact();

	return m_container->HasFreeSpace(itm->GetGridSize());
}

CUICellItem* CUIDragDropListEx::RemoveItem(CUICellItem* itm, bool force_root)
{
	CUICellItem* i				= m_container->RemoveItem		(itm, force_root);
	i->SetOwnerList				((CUIDragDropListEx*)nullptr);
	return						i;
}

u32 CUIDragDropListEx::ItemsCount()
{
	xrCriticalSectionGuard guard(m_container->csUi);
	return (u32)m_container->GetChildWndList().size();
}

bool CUIDragDropListEx::IsOwner(CUICellItem* itm){
	return m_container->IsChild(itm);
}

CUICellItem* CUIDragDropListEx::GetItemIdx(u32 idx)
{
	R_ASSERT(idx < ItemsCount());

	xrCriticalSectionGuard guard(m_container->csUi);
	WINDOW_LIST_it it = m_container->GetChildWndList().begin();
	std::advance(it, idx);

	return (*it)->ui_cast_cell_item();
}

void CUIDragDropListEx::clear_select_armament()
{
	m_container->clear_select_armament();
}
void CUIDragDropListEx::SetCellsVertAlignment(xr_string alignment)
{
	if(strchr(alignment.c_str(), 't'))
	{
		m_virtual_cells_alignment.y = 0;
		return;
	}
	if(strchr(alignment.c_str(), 'b'))
	{
		m_virtual_cells_alignment.y = 2;
		return;
	}
	m_virtual_cells_alignment.y = 1;
}
void CUIDragDropListEx::SetCellsHorizAlignment(xr_string alignment)
{
	if(strchr(alignment.c_str(), 'l'))
	{
		m_virtual_cells_alignment.x = 0;
		return;
	}
	if(strchr(alignment.c_str(), 'r'))
	{
		m_virtual_cells_alignment.x = 2;
		return;
	}
	m_virtual_cells_alignment.x = 1;
}

Ivector2 CUIDragDropListEx::PickCell(const Fvector2& abs_pos) 
{
	return m_container->PickCell(abs_pos);
};

CUICell& CUIDragDropListEx::GetCellAt(const Ivector2& pos) 
{
	return m_container->GetCellAt(pos);
};
// =================================================================================================

CUICellContainer::CUICellContainer(CUIDragDropListEx* parent)
	: m_pParentDragDropList(parent)
	, m_isInventoryGridDisabled(EngineExternal()[EEngineExternalUI::DisableInventoryGrid])
{
	if (m_isInventoryGridDisabled)
	{
		hShader->create("hud\\fog_of_war", "ui\\ui_grid_alt");
	}
	else
	{
		hShader->create("hud\\fog_of_war", "ui\\ui_grid");
	}
//	hShader_selected->create	( "hud\\fog_of_war", "ui_grid_selected" );
	m_cellSpacing.set			( 0, 0 );
}

CUICellContainer::~CUICellContainer()
{
}

bool CUICellContainer::AddSimilar(CUICellItem* itm)
{
	if (!m_pParentDragDropList->IsGrouping() || itm->ChildsCount() != 0)
	{
		return false;
	}

	CUICellItem* i = FindSimilar(itm);
	R_ASSERT(i != itm);
	R_ASSERT(0 == itm->ChildsCount());
	if (i != nullptr)
	{
		i->PushChild(itm);
		itm->SetOwnerList(m_pParentDragDropList);
	}

	return (i != nullptr);
}

CUICellItem* CUICellContainer::FindSimilar(CUICellItem* itm)
{
	xrCriticalSectionGuard guard(csUi);
	for (CUIWindow* child : m_ChildWndList)
	{
#ifdef DEBUG
		CUICellItem* i = child->ui_cast_cell_item();
#else
		CUICellItem* i = (CUICellItem*)(child);
#endif
		R_ASSERT(i != itm);
		if (i->EqualTo(itm))
		{
			return i;
		}
	}

	return nullptr;
}

Ivector2 CUICellContainer::PlacementSize(Ivector2 size) const
{
    if (m_pParentDragDropList->m_singleCellReference) return Ivector2().set(1, 1);
    // One card per stack; legacy lists and the icon atlas keep the source size.
    const auto footprint = InventoryGridLayout::Footprint({size.x, size.y},
        m_pParentDragDropList->GetVerticalPlacement(), m_pParentDragDropList->UsesConceptGrid());
    return Ivector2().set(footprint.x, footprint.y);
}

void CUICellContainer::PlaceItemAtPos(CUICellItem* itm, Ivector2& cell_pos)
{
    const Ivector2 cs = PlacementSize(itm->GetGridSize());

	for(int x=0; x<cs.x; ++x)
	{
		for(int y=0; y<cs.y; ++y)
		{
			CUICell& C		= GetCellAt(Ivector2().set(x,y).add(cell_pos));
			C.SetItem		(itm,(x==0&&y==0));
		}
	}
	// without this will be double compression on wide screens
	// solution works only for "quads" cells
	if (m_pParentDragDropList->GetVerticalPlacement())
	{
		itm->SetWndSize            ( Fvector2().set( (m_cellSize.y*cs.x),        (m_cellSize.y*cs.y)         )    );
	}
	else
	{
		itm->SetWndSize            ( Fvector2().set( (m_cellSize.x*cs.x),        (m_cellSize.y*cs.y)         )    );    
	}

    itm->LayoutInventoryCard(false);
    if (m_pParentDragDropList->UsesConceptGrid() && !m_pParentDragDropList->GetVerticalPlacement())
    {
        const auto& original = itm->GetGridSize();
        const float width = float(cs.x * m_cellSize.x + (cs.x - 1) * m_cellSpacing.x);
        const float height = float(cs.y * m_cellSize.y + (cs.y - 1) * m_cellSpacing.y);
        const float aspect = float(original.x) / float(_max(1, original.y)) * UI().get_current_kx();
        const auto icon = InventoryGridLayout::Fit(width - 8.f, height - 36.f, aspect);
        itm->SetWndSize(Fvector2().set(icon.width, icon.height));
        const float offsetX = (width - icon.width) * .5f;
        const float offsetY = 16.f + (height - 36.f - icon.height) * .5f;
        itm->SetWndPos(Fvector2().set(float((m_cellSize.x + m_cellSpacing.x) * cell_pos.x) + offsetX,
            float((m_cellSize.y + m_cellSpacing.y) * cell_pos.y) + offsetY));
        itm->LayoutInventoryCard(true, -offsetX, -offsetY, width, height);
    }
	else if (!m_pParentDragDropList->GetVirtualCells()) {
		// FX: (Отступ + размер) * позиция грида... Логично
		Fvector2 ValidItemPos = { float((m_cellSpacing.x + m_cellSize.x) * cell_pos.x), float(((m_cellSpacing.y + m_cellSize.y) * cell_pos.y)) };
		itm->SetWndPos(ValidItemPos);
	}
	else
	{
        Fvector2 slotSize = m_pParentDragDropList->GetWndSize();
        if (m_pParentDragDropList->m_useEquipmentIconWidth && m_pParentDragDropList->m_equipmentIconWidth > 8.f)
            slotSize.x = _min(slotSize.x, m_pParentDragDropList->m_equipmentIconWidth);
        if (m_pParentDragDropList->m_fitEquipmentIcon)
        {
            const bool vertical = m_pParentDragDropList->GetVerticalPlacement();
            const auto& source = itm->GetGridSize();
            const float aspect = vertical ? float(source.y) / float(_max(1, source.x))
                                          : float(source.x) / float(_max(1, source.y));
            const auto fit = InventoryGridLayout::Fit(slotSize.x - 8.f, slotSize.y - 8.f,
                aspect * UI().get_current_kx());
            if (fit.width > 0.f && fit.height > 0.f)
            {
                itm->SetWndSize(Fvector2().set(vertical ? fit.height : fit.width,
                    vertical ? fit.width : fit.height));
                itm->SetWndPos(Fvector2().set((slotSize.x - fit.width) * .5f,
                    (slotSize.y - fit.height) * .5f));
            }
        }
        else
        {
		Fvector2 AlignPos = slotSize;

		// FX: We get the coordinates from the center of the window, taking into account the size of the item
		AlignPos.sub(Fvector2().set(m_cellSize.x * cs.x,m_cellSize.y * cs.y));
		AlignPos.div(2);

		itm->SetWndPos(AlignPos);
        }
	}


	AttachChild				(itm);
	itm->OnAfterChild		(m_pParentDragDropList);
}

CUICellItem* CUICellContainer::RemoveItem(CUICellItem* itm, bool force_root)
{
	{
		xrCriticalSectionGuard guard(csUi);
		for (WINDOW_LIST_it it = m_ChildWndList.begin(); m_ChildWndList.end() != it; ++it)
		{
			CUICellItem* i = (CUICellItem*)(*it);

			if (i->HasChild(itm))
			{
				CUICellItem* iii = i->PopChild(itm);
				R_ASSERT(0 == iii->ChildsCount());
				return				iii;
			}
		}
	}

	if(!force_root && itm->ChildsCount())
	{
		CUICellItem* iii	=	itm->PopChild(nullptr);
		R_ASSERT			(0==iii->ChildsCount());
		return				iii;
	}

	Ivector2 pos			= GetItemPos(itm);
    const Ivector2 cs = PlacementSize(itm->GetGridSize());

	for(int x=0; x<cs.x;++x)
		for(int y=0; y<cs.y;++y)
		{
			CUICell& C		= GetCellAt(Ivector2().set(x,y).add(pos));
			C.Clear			();
		}

	itm->SetOwnerList		(nullptr);
	DetachChild				(itm);
	return					itm;
}

Ivector2 CUICellContainer::FindFreeCell	(const Ivector2& _size)
{
	Ivector2 tmp;
    const Ivector2 size = PlacementSize(_size);

    for (;;)
    {
        for (tmp.y = 0; tmp.y <= m_cellsCapacity.y - size.y; ++tmp.y)
            for (tmp.x = 0; tmp.x <= m_cellsCapacity.x - size.x; ++tmp.x)
                if (IsRoomFree(tmp, _size)) return tmp;
        if (!m_pParentDragDropList->IsAutoGrow()) break;
        R_ASSERT2(size.x > 0 && size.y > 0 && size.x <= m_cellsCapacity.x,
            "item footprint cannot fit in this inventory list");
        Grow();
    }
    {
		m_pParentDragDropList->Compact		();
		for(tmp.y=0; tmp.y<=m_cellsCapacity.y-size.y; ++tmp.y )
			for(tmp.x=0; tmp.x<=m_cellsCapacity.x-size.x; ++tmp.x )
				if(IsRoomFree(tmp,_size))
					return  tmp;

		R_ASSERT2		(0,"there are no free room to place item");
	}
	return			tmp;
}

bool CUICellContainer::HasFreeSpace		(const Ivector2& _size)
{
	Ivector2 tmp;
    const Ivector2 size = PlacementSize(_size);

	for(tmp.y=0; tmp.y<=m_cellsCapacity.y-size.y; ++tmp.y )
		for(tmp.x=0; tmp.x<=m_cellsCapacity.x-size.x; ++tmp.x )
			if(IsRoomFree(tmp,_size))
				return true;

	return false;
}

bool CUICellContainer::IsRoomFree(const Ivector2& pos, const Ivector2& _size)
{
	Ivector2 tmp;

    const Ivector2 size = PlacementSize(_size);

	for(tmp.x =pos.x; tmp.x<pos.x+size.x; ++tmp.x)
		for(tmp.y =pos.y; tmp.y<pos.y+size.y; ++tmp.y)
		{
			if(!ValidCell(tmp))		return		false;

			CUICell& C				= GetCellAt(tmp);

			if(!C.Empty())			return		false;
		}
	return true;
}

void CUICellContainer::GetTexUVLT(Fvector2& uv, u32 col, u32 row, u8 select_mode)
{
	float sliceStart = 0.0f;
	switch (select_mode)
	{
	case 0:
		sliceStart = 0.00f;
		break;
	case 1:
		sliceStart = 0.25f;
		break;
	case 2:
		sliceStart = 0.50f;
		break;
	case 3:
		sliceStart = 0.75f;
		break;
	default:
		sliceStart = 0.00f;
		break;
	}

	if (m_isInventoryGridDisabled)
	{
		// Slide the sampling window within each 0.25 select strip so repeating vertical atlas detail does not line up across cells.
		const u32 mix = col * 0x9E3779B9u + row * 0x85EBCA6Bu;
		const float t = float(mix % 1024u) / 1023.0f;
		const float slideRoom = 0.25f - kInventoryCellUSpanGridDisabled;
		uv.set(sliceStart + t * slideRoom, 0.0f);
	}
	else
	{
		uv.set(sliceStart, 0.0f);
	}
}


void CUICellContainer::SetCellsCapacity(const Ivector2& c)
{
	m_cellsCapacity				= c;
	m_cells.resize				(c.x*c.y);
	ReinitSize					();
}

void CUICellContainer::SetCellSize(const Ivector2& new_sz)
{
	m_cellSize					= new_sz;
	ReinitSize					();
}

void CUICellContainer::SetCellsSpacing(const Ivector2& c)
{
	m_cellSpacing				= c;
	ReinitSize					();
}

Ivector2 CUICellContainer::TopVisibleCell()
{
	return Ivector2().set	(0, iFloor(m_pParentDragDropList->ScrollPos()/float(CellSize().y+m_cellSpacing.y)));
}

CUICell& CUICellContainer::GetCellAt(const Ivector2& pos)
{
	R_ASSERT			(ValidCell(pos));
	CUICell&	c		= m_cells[m_cellsCapacity.x*pos.y+pos.x];
	return				c;
}

Ivector2 CUICellContainer::GetItemPos(CUICellItem* itm)
{
	for(int x=0; x<m_cellsCapacity.x ;++x)
		for(int y=0; y<m_cellsCapacity.y ;++y){
			Ivector2 p;
			p.set(x,y);
		if(GetCellAt(p).m_item==itm)
			return p;
		}

		R_ASSERT(0);
		return Ivector2().set(-1,-1);
}

u32 CUICellContainer::GetCellsInRange(const Irect& rect, UI_CELLS_VEC& res)
{
	res.resize(0);
	for(int x=rect.x1;x<=rect.x2;++x)
		for(int y=rect.y1;y<=rect.y2;++y)
			res.push_back	(GetCellAt(Ivector2().set(x,y)));

	res.erase(std::unique(res.begin(), res.end()), res.end());
	return (u32)res.size();
}

void CUICellContainer::ReinitSize()
{
	Ivector2							sz;
	sz.add								(CellsSpacing(), CellSize());
	sz.mul								(CellsCapacity());
	sz.sub								(CellsSpacing());

	SetWndSize							(Fvector2().set(sz.x,sz.y));
	m_pParentDragDropList->ReinitScroll	();
}

void CUICellContainer::Grow()
{
	SetCellsCapacity	(Ivector2().set(m_cellsCapacity.x,m_cellsCapacity.y+1));
}

void CUICellContainer::Shrink()
{
}

bool CUICellContainer::ValidCell(const Ivector2& pos) const
{
	return !(pos.x<0 || pos.y<0 || pos.x>=m_cellsCapacity.x || pos.y>=m_cellsCapacity.y);
}

// FFx0001 add support ignore items by ids
void CUICellContainer::ClearAll(bool bDestroy, xr_vector<u16> IgnoredItemsIds)
{
	bool DeepSearch = false;
	size_t cnt = IgnoredItemsIds.size();

	if (!IgnoredItemsIds.empty())
	{
		DeepSearch = true;
	}

	for (CUICell& cell : m_cells)
	{
		bool IsIgnored = false;
		if (DeepSearch)
		{
			if (CUICellItem* ci = cell.m_item)
			{
				if (PIItem item = (PIItem)(ci->m_pData))
				{
					u16 ItemId = item->object_id();
					for (size_t i = 0; i < cnt; i++)
					{
						if (IgnoredItemsIds[i] == ItemId)
						{
							IsIgnored = true;
							break;
						}
					}
				}
			}
		}

		if (!IsIgnored)
		{
			cell.Clear();
		}
	}

	xrCriticalSectionGuard guard(csUi);

    for (size_t index = m_ChildWndList.size(); index > 0; --index)
    {
        CUIWindow* w = m_ChildWndList[index - 1];
        CUICellItem* wc = w ? w->ui_cast_cell_item() : nullptr;
        if (!wc) continue;
        VERIFY(!wc->IsAutoDelete());

		bool IsIgnored = false;
		if (DeepSearch && wc->m_pData) {
			u16 ItemId = ((PIItem)(wc->m_pData))->object_id();
			for (size_t i = 0; i < cnt; i++)
			{
				if (IgnoredItemsIds[i] == ItemId)
				{
					IsIgnored = true;
					break;
				}
			}
		}

		if (!IsIgnored) {
			DetachChild(wc);

			while (wc->ChildsCount())
			{
				CUICellItem* ci = wc->PopChild(nullptr);
				R_ASSERT(ci->ChildsCount() == 0);

				if (bDestroy)
				{
					// During bulk UI list cleanup item game objects may already be invalid.
					// Prevent CUICellItem destructor from dereferencing m_pData callbacks.
					ci->m_b_destroy_childs = false;
					ci->m_pData = nullptr;
					delete_data(ci);
				}
			}

			if (bDestroy)
			{
				// Same safety as for child cells: do not touch stale inventory object.
				wc->m_b_destroy_childs = false;
				wc->m_pData = nullptr;
				delete_data(wc);
			}
		}

	}
}

Ivector2 CUICellContainer::PickCell(const Fvector2& abs_pos)
{
	Ivector2 res;
	Fvector2 ap;
	GetAbsolutePos	(ap);
	ap.sub			(abs_pos);
	ap.mul			(-1);
    if (m_cellsCapacity.x <= 0 || m_cellsCapacity.y <= 0 || m_cellSize.x <= 0 || m_cellSize.y <= 0)
        return Ivector2().set(-1, -1);
    const int pitchX = m_cellSize.x + m_cellSpacing.x;
    const int pitchY = m_cellSize.y + m_cellSpacing.y;
    res.x = iFloor(ap.x / float(pitchX));
    res.y = iFloor(ap.y / float(pitchY));
	if(!ValidCell(res))		
		res.set(-1, -1);
	return res;
}


void CUICellContainer::Draw()
{
	Frect clientArea;
	m_pParentDragDropList->GetClientArea(clientArea);

	Ivector2			cell_cnt = m_pParentDragDropList->CellsCapacity();
	if					(cell_cnt.x==0 || cell_cnt.y==0)	return;

	Ivector2			cell_sz = CellSize();
	cell_sz.add			(m_cellSpacing);

	Irect				tgt_cells;
	tgt_cells.lt		= TopVisibleCell();
	tgt_cells.x2		= iFloor( (float(clientArea.width())+float(cell_sz.x)-EPS)/float(cell_sz.x)) + tgt_cells.lt.x;
	tgt_cells.y2		= iFloor( (float(clientArea.height())+float(cell_sz.y)-EPS)/float(cell_sz.y)) + tgt_cells.lt.y;

	clamp				(tgt_cells.x2, 0, cell_cnt.x-1);
	clamp				(tgt_cells.y2, 0, cell_cnt.y-1);

	Fvector2			lt_abs_pos;
	GetAbsolutePos		(lt_abs_pos);

	Fvector2					drawLT;
	drawLT.set					(lt_abs_pos.x+tgt_cells.lt.x*cell_sz.x, lt_abs_pos.y+tgt_cells.lt.y*cell_sz.y);
	UI().ClientToScreenScaled	(drawLT, drawLT.x, drawLT.y);

	const Fvector2 pts[6] =		{{0.0f,0.0f},{1.0f,0.0f},{1.0f,1.0f},
								 {0.0f,0.0f},{1.0f,1.0f},{0.0f,1.0f}};
    Ivector2 hoverCell = Ivector2().set(-1, -1);
    if (m_pParentDragDropList->UsesConceptGrid())
    {
        const auto cursor = GetUICursor().GetCursorPosition();
        if (clientArea.in(cursor.x, cursor.y)) hoverCell = PickCell(cursor);
    }
	const float texUSpan = m_isInventoryGridDisabled ? kInventoryCellUSpanGridDisabled : 0.25f;
	const float texVSpan = 1.0f;
	const Fvector2 uvs[6] =		{{0.0f,0.0f},{texUSpan,0.0f},{texUSpan,texVSpan},
								 {0.0f,0.0f},{texUSpan,texVSpan},{0.0f,texVSpan}};

	// calculate cell size in screen pixels
	Fvector2 f_len, sp_len;
	UI().ClientToScreenScaled(f_len, float(CellSize().x), float(CellSize().y) );
	UI().ClientToScreenScaled(sp_len, float(CellsSpacing().x), float(CellsSpacing().y) );

	GetCellsInRange(tgt_cells,m_cells_to_draw);

	// fill cell buffer
	u32 max_prim_cnt = ((tgt_cells.width()+1)*(tgt_cells.height()+1)*6);
	UIRender->StartPrimitive	(max_prim_cnt, IUIRender::ptTriList, UI().m_currentPointType);

//	u32 cell_i = 0;
	for ( int x = 0; x <= tgt_cells.width(); ++x )
	{
		for ( int y = 0; y <= tgt_cells.height(); ++y/*, ++cell_i*/ )
		{
			Fvector2			rect_offset;
			rect_offset.set		( (drawLT.x + f_len.x*x + sp_len.x*x), (drawLT.y + f_len.y*y + sp_len.y*y) );

			Ivector2 cpos;
			cpos.set( x, y );
			cpos.add( TopVisibleCell() );
			CUICell& ui_cell = GetCellAt( cpos );
			
			u8 select_mode = 0;
			if ( !ui_cell.Empty() )
			{
				if ( ui_cell.m_item->m_cur_mark )
				{
					select_mode = 2;
				}
				else if ( ui_cell.m_item->m_selected )
				{
					select_mode = 1;
				}
				else if ( ui_cell.m_item->m_select_armament )
				{
					select_mode = 3;
				}
				else if (ui_cell.m_item->m_select_equipped)
				{
					select_mode = 2;
				}
			}
			
            if (!select_mode && hoverCell.x == cpos.x && hoverCell.y == cpos.y) select_mode = 3;
			Fvector2			tp;
			GetTexUVLT			(tp, tgt_cells.x1+x, tgt_cells.y1+y, select_mode);

			//for (u32 k=0; k<6; ++k,++pv)
			for ( u32 k = 0; k < 6; ++k )
			{
				const Fvector2& p	= pts[k];
				const Fvector2& uv	= uvs[k];
				//pv->set			(iFloor(drawLT.x + p.x*(f_len.x) + f_len.x*x)-0.5f, 
				//				 iFloor(drawLT.y + p.y*(f_len.y) + f_len.y*y)-0.5f, 
				//				 0xFFFFFFFF,tp.x+uv.x,tp.y+uv.y);
				UIRender->PushPoint(iFloor( rect_offset.x + p.x*(f_len.x) )-0.5f, 
									iFloor( rect_offset.y + p.y*(f_len.y) )-0.5f,
									0,
									m_pParentDragDropList->back_color,
									tp.x+uv.x, tp.y+uv.y);
			}//for k
		}//for y
	}// for x
	UI().PushScissor					(clientArea);

	UIRender->SetShader( *hShader );
	UIRender->FlushPrimitive();

	//draw shown items in range
	if ( m_cells_to_draw.size() )
	{
		UI_CELLS_VEC_IT it = m_cells_to_draw.begin();
		for ( ; it != m_cells_to_draw.end(); ++it ) // all cells
		{
			CUICell& cell = (*it);
			if ( !cell.Empty() && (cell.m_item->m_drawn_frame != Device.dwFrame) )
			{
				cell.m_item->Draw();
			}
		}
	}

	UI().PopScissor			();
}

void CUICellContainer::clear_select_armament()
{
	UI_CELLS_VEC_IT itb = m_cells.begin();
	UI_CELLS_VEC_IT ite = m_cells.end();
	for ( ; itb != ite; ++itb )
	{
		CUICell& cell = (*itb);
		if ( cell.m_item )
		{
			cell.m_item->m_select_armament = false;
		}
	}
}

#undef ty
#undef tx