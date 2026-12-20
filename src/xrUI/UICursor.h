#pragma once
#include "ui_base.h"

class UI_API CUIStatic;

class UI_API CUICursor :	
	public pureRender,
	public pureScreenResolutionChanged
{
	bool			bVisible;
	Fvector2		vPos;
	Fvector2		vPrevPos;
	CUIStatic*		m_static;
	u32 m_skipSceneFrame = u32(-1);
	void DrawCursor();
	void			InitInternal				();
public:
					CUICursor					();
	virtual			~CUICursor					();
	virtual void	OnRender					();
	void DrawInRenderTarget();
	void SuppressSceneCursorForFrame();
	
	Fvector2		GetCursorPositionDelta		();

	Fvector2		GetCursorPosition			();
	void			SetUICursorPosition			(Fvector2 pos);
	void			UpdateCursorPosition		(int _dx, int _dy);
	virtual void	OnScreenResolutionChanged	();

	bool			IsVisible					() {return bVisible;}
	void			Show();
	void			Hide						() {bVisible = false;}
};
