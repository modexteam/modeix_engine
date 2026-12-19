#pragma once
#include "UIGameCustom.h"
#include "game_graph_space.h"

class CUITradeWnd;			
class CUITalkWnd;			
class CInventory;

class game_cl_Single;
class CChangeLevelWnd;
class CUIMessageBox;
class CInventoryBox;
class CInventoryOwner;
class CQuestMarkerDialog;

namespace QuestMarkerOptions
{
	enum Mode { Off, Story, All, ModeCount };
	constexpr int MinSize = 16;
	constexpr int MaxSize = 64;
	constexpr int MinOpacity = 30;
	extern int mode, size, opacity, distance, trace;
}

class CUIGameSP : public CUIGameCustom
{
private:
	game_cl_Single*		m_game;
	CQuestMarkerDialog* m_questMarkers;
	typedef CUIGameCustom inherited;
public:
	CUIGameSP									();
	virtual				~CUIGameSP				();

	virtual void		SetClGame				(game_cl_GameState* g);
	virtual bool		IR_UIOnKeyboardPress	(int dik);
	virtual void _BCL	OnFrame					();

 
	void Render() override;


	SDrawStaticStruct*	m_game_objective;
};


