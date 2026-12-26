////////////////////////////////////////////////////////////////////////////
//	Module 		: alife_switch_manager.h
//	Created 	: 25.12.2002
//  Modified 	: 12.05.2004
//	Author		: Dmitriy Iassenev
//	Description : ALife Simulator switch manager
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "alife_simulator_base.h"
#include "ALifeCrowdBudget.h"

class CALifeSwitchManager : public virtual CALifeSimulatorBase, CRandom {
protected:
	typedef CALifeSimulatorBase				inherited;
	typedef ALife::OBJECT_VECTOR			OBJECT_VECTOR;

protected:
	float			m_switch_distance;
	float			m_switch_factor;
	float			m_online_distance;
	float			m_offline_distance;

private:
	OBJECT_VECTOR	m_saved_chidren;
    ALifeCrowd::Budget m_crowdBudget;
    u64 m_crowdStarted = 0;
    unsigned m_crowdPromote = 0, m_crowdDemote = 0, m_crowdReserve = 0, m_crowdTimeUs = 0;
    unsigned m_crowdScanUs = 0, m_crowdVisited = 0;
    float m_crowdRadius = 0.f, m_crowdNear = 0.f, m_crowdHysteresis = 0.f;
    bool m_crowdEnabled = false, m_crowdPass = false;

protected:
			bool	synchronize_location	(CSE_ALifeDynamicObject	*object);

public:
    void configure_crowd(LPCSTR section);
    void begin_crowd_pass(u32 frame);
    bool crowd_can_scan();
    void end_crowd_pass() { m_crowdPass = false; }
    bool crowd_applies(const CSE_ALifeDynamicObject& object) const;
    float crowd_distance(bool online) const;
    bool crowd_promote(unsigned count, float distance);
    bool crowd_demote(unsigned count);
			void	try_switch_online		(CSE_ALifeDynamicObject	*object);
			void	try_switch_offline		(CSE_ALifeDynamicObject	*object);
			void	switch_online			(CSE_ALifeDynamicObject	*object);
			void	switch_offline			(CSE_ALifeDynamicObject	*object);
			void	remove_online			(CSE_ALifeDynamicObject	*object, bool update_registries = true);
			void	add_online				(CSE_ALifeDynamicObject	*object, bool update_registries = true);

public:
	IC				CALifeSwitchManager		(xrServer *server, LPCSTR section);
	virtual			~CALifeSwitchManager	();
			void	switch_object			(CSE_ALifeDynamicObject	*object);
	IC		float	online_distance			() const;
	IC		float	offline_distance		() const;
	IC		float	switch_distance			() const;
	IC		void	set_switch_distance		(float switch_distance);
	IC		void	set_switch_factor		(float switch_factor);
};

#include "alife_switch_manager_inline.h"