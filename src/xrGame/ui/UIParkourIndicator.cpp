#include "StdAfx.h"
#include "UIParkourIndicator.h"
#include "../../xrUI/UIXmlInit.h"
#include "../../xrUI/Widgets/UIStatic.h"
#include "../Actor.h"
#include "../ParkourSettings.h"
#include "../Level.h"

CUIParkourIndicator::CUIParkourIndicator()
{
}

CUIParkourIndicator::~CUIParkourIndicator()
{
}

void CUIParkourIndicator::Init(CUIXml* xml, LPCSTR path)
{
    XML_NODE* stored = xml->GetLocalRoot();
    xml->SetLocalRoot(xml->NavigateToNode(path, 0));

    CUIXmlInit xmlInit;
    xmlInit.InitWindow(*xml, "", 0, this);

    m_promptStatic = xr_new<CUIStatic>();
    m_promptStatic->SetAutoDelete(true);
    AttachChild(m_promptStatic);
    if (xml->NavigateToNode("prompt", 0))
        xmlInit.InitStatic(*xml, "prompt", 0, m_promptStatic);

    m_wheelStatic = xr_new<CUIStatic>();
    m_wheelStatic->SetAutoDelete(true);
    AttachChild(m_wheelStatic);
    if (xml->NavigateToNode("wheel", 0))
        xmlInit.InitStatic(*xml, "wheel", 0, m_wheelStatic);

    Show(false);
    xml->SetLocalRoot(stored);
}

void CUIParkourIndicator::SetVisible(bool show, float holdProgress)
{
    m_targetAlpha = show ? 255.f : 0.f;

    if (m_promptStatic)
    {
        // Scale the prompt alpha with the overall fade.
        const u32 a = iFloor(_min(m_alpha, 255.f));
        m_promptStatic->SetTextColor(subst_alpha(m_promptStatic->GetTextColor(), a));
        m_promptStatic->Show(show);
    }

    if (m_wheelStatic)
    {
        m_wheelStatic->Show(show && holdProgress > 0.f);
        if (holdProgress > 0.f)
        {
            // Tint wheel alpha to represent hold progress.
            const u32 wa = iFloor(holdProgress * 255.f);
            m_wheelStatic->SetTextureColor(color_argb(wa, 255, 255, 255));
        }
    }

    Show(show || m_alpha > 1.f);
}

void CUIParkourIndicator::Update()
{
    inherited::Update();

    // Smooth fade towards target alpha.
    const float speed = ParkourSettings::PromptFadeSpeed();
    const float dt = Device.fTimeDelta;
    if (m_alpha < m_targetAlpha)
        m_alpha = _min(m_alpha + speed * 255.f * dt, m_targetAlpha);
    else if (m_alpha > m_targetAlpha)
        m_alpha = _max(m_alpha - speed * 255.f * dt, m_targetAlpha);

    if (!Actor())
        return;

    const bool candidate = Actor()->IsLedgeGrabCandidate();
    const float holdProgress = Actor()->LedgeGrabHoldProgress();
    SetVisible(candidate, holdProgress);
}

void CUIParkourIndicator::Draw()
{
    if (m_alpha < 1.f && m_targetAlpha < 1.f)
        return;
    inherited::Draw();
}
