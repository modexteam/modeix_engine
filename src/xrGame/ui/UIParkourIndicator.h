#pragma once
#include "../../xrUI/Widgets/UIWindow.h"
#include "../../xrUI/Widgets/UIStaticItem.h"

class CUIXml;

class CUIParkourIndicator : public CUIWindow
{
    CUIStaticItem m_tile;
    bool m_initialized = false;
    float m_alpha = 0.f;

public:
    void Init(CUIXml* xml, LPCSTR path);
    void Update() override;
    void Draw() override;
};
