#pragma once
#include "../../xrUI/Widgets/UIWindow.h"

class CUIStatic;
class CUIXml;

// Draws a translucent parkour prompt ("[SPACE] Climb") and a hold-progress wheel
// on the HUD. Visibility is driven by CActor::IsLedgeGrabCandidate / LedgeGrabHoldProgress.
class CUIParkourIndicator : public CUIWindow
{
    typedef CUIWindow inherited;

    CUIStatic* m_promptStatic = nullptr;      // "[icon] Climb" text
    CUIStatic* m_wheelStatic  = nullptr;      // progress wheel overlay
    float      m_alpha        = 0.f;          // current fade alpha (0..255)
    float      m_targetAlpha  = 0.f;

public:
                CUIParkourIndicator();
    virtual    ~CUIParkourIndicator();

    void        Init           (CUIXml* xml, LPCSTR path);
    virtual void Update        () override;
    virtual void Draw          () override;

    void        SetVisible     (bool show, float holdProgress = -1.f);
};
