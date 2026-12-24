#pragma once

#include "../../xrUI/Widgets/UIDialogWnd.h"
#include "../encyclopedia_article_defs.h"

class CInventoryOwner;
class IRenderVisual;
class CUIFrameLineWnd;
class CUI3tButton;
class CUITabControl;
class CUIStatic;
class CUICharacterInfo;
class CUIListBox;
class CUIListWnd;
class CGameFont;
class CUIScrollView;
class CUITextWnd;
class CUIXml;
class CUIFrameWindow;
class UIHint;

class CUITaskWnd;
class CUIFactionWarWnd;
class CUIRankingWnd;
class CUILogsWnd;
class CUIAnimatedStatic;
class UIHint;
class CMapSpot;
class CUIPdaContactsWnd;
class CUIPdaResearch;

class CUIPdaWnd: public CUIDialogWnd
{
	typedef CUIDialogWnd	inherited;
protected:
	CUITabControl*			UITabControl;
	CUI3tButton*			m_btn_close;

	CUIStatic*				UIMainPdaFrame;
	CUIStatic*				UINoice;
	
	CUIStatic*				m_caption;
	shared_str				m_caption_const;
	CUIAnimatedStatic*		m_anim_static;
	CUITextWnd*				m_clock;

	// Текущий активный диалог
	CUIWindow*				m_pActiveDialog;
	shared_str				m_sActiveSection;

	UIHint*					m_hint_wnd;

private:
	CUIWindow* m_progressionView = nullptr;
	CUIListWnd* m_articleList = nullptr;
	CUIStatic* m_articleTitle = nullptr;
	CGameFont* m_articleGroupFont = nullptr;
	CGameFont* m_articleItemFont = nullptr;
	u32 m_articleGroupColor = 0;
	u32 m_articleItemColor = 0;
	CUIScrollView* m_articleDetail = nullptr;
	CUIListBox* m_rankList = nullptr;
	void FillRankList();
	void ShowRankSelection();
	void OpenStalkerProfile();
	void CloseStalkerProfile();
	void PrepareStalkerProfile();
	CUIWindow* m_stalkerProfile = nullptr;
	CUICharacterInfo* m_stalkerDossier = nullptr;
	CUI3tButton* m_profileButton = nullptr;
	CUI3tButton* m_profileBack = nullptr;
	CUIStatic* m_profileViewport = nullptr;
	CUIStatic* m_profileUnavailable = nullptr;
	CUIStatic* m_profileLock = nullptr;
	CUIScrollView* m_profileWeapons = nullptr;
	IRenderVisual* m_profileModel = nullptr;
	u16 m_profileId = u16(-1);
	bool m_profileOpen = false;
	bool m_profileTextureReady = false;
	void FillArticleList();
	CUIWindow* m_ranksView = nullptr;
	CUICharacterInfo* m_rankProfile = nullptr;
	CUIPdaResearch* m_researchView = nullptr;
	xr_vector<shared_str> m_articleIds;
	int m_progressionRow = 0;
	void ShowArticle();
	bool m_isSetActiveSubdialog = false;
	const char* m_onSetActiveSubdialog = {};
	u32 m_renderOnHudFrame = u32(-1);
	u16 m_pdaRestoreSlot = u16(-1);
	bool m_pdaRequestedSlot = false;
	bool m_pdaReleasePending = false;
	bool m_pdaEquipPending = false;
	bool m_pdaHeldMode = false;
	bool m_pdaFocused = false;
	bool m_pdaClickDown = false;
	void ResetPdaInputMode(bool showFallbackCursor);
	bool m_pdaScreenReported = false;
	u32 m_pdaEquipStarted = 0;
	u32 m_pdaEquipNextTry = 0;
	CUIStatic* m_pdaScreenBackground = nullptr;
	void DrawContents();

public:
	CUITaskWnd*				pUITaskWnd;
	CUIFactionWarWnd*		pUIFactionWarWnd;
	CUIRankingWnd*			pUIRankingWnd;
	CUILogsWnd*				pUILogsWnd;
	CUIPdaContactsWnd*		UIPdaContactsWnd;

	CMapSpot*				pSelectedMapSpot;

	virtual void			Reset				();
	virtual CUIWindow* ui_cast_window() { return this; }

public:
							CUIPdaWnd			();
	virtual					~CUIPdaWnd			();

	virtual void 			Init				();

	virtual void 			SendMessage			(CUIWindow* pWnd, s16 msg, void* pData = NULL);

	virtual void 			Draw				();

void SetRenderOnHud(bool enabled)
{
    m_renderOnHudFrame = enabled ? Device.dwFrame : u32(-1);
}

void DrawOnHud();
void UpdatePdaEquip();

	virtual void 			Update				();
	virtual void 			Show				(bool status);
	bool OnMouseAction(float x, float y, EUIMessages mouse_action) override;
	bool OnKeyboardHold(int dik) override;
	bool NeedCursor() const override { return !m_pdaHeldMode || m_pdaFocused; }
	bool RouteUnconsumedInputToLevel() const override { return m_pdaHeldMode; }
	bool IsPdaFocused() const { return m_pdaHeldMode && m_pdaFocused; }
	virtual bool			OnKeyboardAction			(int dik, EUIMessages keyboard_action);
		
			UIHint*			get_hint_wnd		() const { return m_hint_wnd; }
			void			DrawHint			();

			void			SetActiveCaption	();
			void			SetCaption			(LPCSTR text);
			void			Show_SecondTaskWnd	(bool status);
			void			Show_MapLegendWnd	(bool status);

			void 			SetActiveDialog		(CUIWindow* pUI) 	{ m_pActiveDialog = pUI; };
			CUIWindow*		GetActiveDialog		() 					{return m_pActiveDialog;};
			LPCSTR			GetActiveSection	()					{return m_sActiveSection.c_str();};
			CUITabControl*	GetTabControl		()					{return UITabControl;};
	

			void			SetActiveSubdialog	(const shared_str& section);
			void			SetActiveSubdialog_script(LPCSTR section)				{ SetActiveSubdialog((const shared_str&)section); };
	bool StopAnyMove() override { return IsPdaFocused(); }

			void			UpdatePda			();
			void			UpdateRankingWnd	();
			DECLARE_SCRIPT_REGISTER_FUNCTION
};
