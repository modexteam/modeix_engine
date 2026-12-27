////////////////////////////////////////////////////////////////////////////
//	Module 		: alife_switch_manager.cpp
//	Created 	: 25.12.2002
//  Modified 	: 12.05.2004
//	Author		: Dmitriy Iassenev
//	Description : ALife Simulator switch manager
////////////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "alife_switch_manager.h"
#include "xrServer_Objects_ALife.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include "alife_schedule_registry.h"
#include "../game_level_cross_table.h"
#include "xrServer.h"
#include "ai_space.h"
#include "level_graph.h"

#ifdef DEBUG
#	include "level.h"
#endif // DEBUG

using namespace ALife;

void CALifeSwitchManager::configure_crowd(LPCSTR section)
{
    m_crowdEnabled = READ_IF_EXISTS(pSettings, r_bool, section, "crowd_alife", false);
    m_crowdRadius = clampr(READ_IF_EXISTS(pSettings, r_float, section, "crowd_online_radius", 65.f), 15.f, 300.f);
    m_crowdNear = clampr(READ_IF_EXISTS(pSettings, r_float, section, "crowd_near_radius", 25.f), 5.f, m_crowdRadius);
    m_crowdHysteresis = clampr(READ_IF_EXISTS(pSettings, r_float, section, "crowd_hysteresis", 20.f), 5.f, 100.f);
    m_crowdPromote = clampr(READ_IF_EXISTS(pSettings, r_u32, section, "crowd_promote_per_frame", 8u), 1u, 128u);
    m_crowdDemote = clampr(READ_IF_EXISTS(pSettings, r_u32, section, "crowd_demote_per_frame", 12u), 1u, 128u);
    m_crowdReserve = m_crowdPromote / 2;
    m_crowdTimeUs = clampr(READ_IF_EXISTS(pSettings, r_u32, section, "crowd_promotion_us", 1500u), 100u, 20000u);
    m_crowdScanUs = clampr(READ_IF_EXISTS(pSettings, r_u32, section, "crowd_scan_us", 2500u), 500u, 20000u);
    m_crowdBudget = {};
    m_crowdPass = false;
}

void CALifeSwitchManager::begin_crowd_pass(u32 frame)
{
    if (!m_crowdEnabled) return;
    if (!m_crowdBudget.initialized || m_crowdBudget.frame != frame)
    {
        m_crowdBudget.Begin(frame);
        m_crowdStarted = CPU::QPC();
        m_crowdVisited = 0;
    }
    m_crowdPass = true;
}

bool CALifeSwitchManager::crowd_can_scan()
{
    if (!m_crowdPass) return true;
    if (m_crowdVisited && double(CPU::QPC() - m_crowdStarted) * 1000000. >=
        double(CPU::qpc_freq) * m_crowdScanUs) return false;
    ++m_crowdVisited;
    return true;
}

bool CALifeSwitchManager::crowd_applies(const CSE_ALifeDynamicObject& object) const
{
    return m_crowdPass && object.ID_Parent == ALife::_OBJECT_ID(-1) &&
        object.m_story_id == INVALID_STORY_ID && object.m_spawn_story_id == INVALID_SPAWN_STORY_ID;
}

float CALifeSwitchManager::crowd_distance(bool online) const
{
    return online ? ALifeCrowd::LimitedDistance(offline_distance(), m_crowdRadius + m_crowdHysteresis)
                  : ALifeCrowd::LimitedDistance(online_distance(), m_crowdRadius);
}

bool CALifeSwitchManager::crowd_promote(unsigned count, float distance)
{
    const bool withinPriorityRadius = distance <= m_crowdNear;
    const bool expired = !withinPriorityRadius && double(CPU::QPC() - m_crowdStarted) * 1000000. >=
        double(CPU::qpc_freq) * m_crowdTimeUs;
    return m_crowdBudget.Promote(count, m_crowdPromote, m_crowdReserve, withinPriorityRadius, expired);
}

bool CALifeSwitchManager::crowd_demote(unsigned count)
{
    return m_crowdBudget.Demote(count, m_crowdDemote);
}

struct remove_non_savable_predicate {
	xrServer			*m_server;

	IC		 remove_non_savable_predicate(xrServer *server)
	{
		VERIFY			(server);
		m_server		= server;
	}

	IC	bool operator()	(const ALife::_OBJECT_ID &id) const
	{
		CSE_Abstract	*object = m_server->game->get_entity_from_eid(id);
		VERIFY			(object);
		CSE_ALifeObject	*alife_object = smart_cast<CSE_ALifeObject*>(object);
		VERIFY			(alife_object);
		return			(!alife_object->can_save());
	}
};

CALifeSwitchManager::~CALifeSwitchManager	()
{
}

void CALifeSwitchManager::add_online(CSE_ALifeDynamicObject *object, bool update_registries)
{
	PROF_EVENT("ALife/add_online")
	VERIFY							((ai().game_graph().vertex(object->m_tGraphID)->level_id() == graph().level().level_id()));

	object->m_bOnline				= true;

	NET_Packet						tNetPacket;
	CSE_Abstract					*l_tpAbstract = smart_cast<CSE_Abstract*>(object);
	server().entity_Destroy			(l_tpAbstract);
	object->s_flags.bor				(M_SPAWN_UPDATE);
	ClientID						clientID;
	clientID.set					(server().GetServerClient() ? server().GetServerClient()->ID.value() : 0);
	server().Process_spawn			(tNetPacket,clientID,FALSE,l_tpAbstract);
	object->s_flags.band				(u16(-1) ^ M_SPAWN_UPDATE);
	//R_ASSERT3						(!object->used_ai_locations() || ai().level_graph().valid_vertex_id(object->m_tNodeID),"Invalid vertex for object ",object->name_replace());

#ifdef DEBUG
	if (psAI_Flags.test(aiALife))
		Msg							("[LSS] Spawning object [%s][%s][%d]",object->name_replace(),*object->s_name,object->ID);
#endif

	object->add_online				(update_registries);
}

void CALifeSwitchManager::remove_online(CSE_ALifeDynamicObject *object, bool update_registries)
{
	PROF_EVENT("ALife/remove_online");
	object->m_bOnline			= false;
	
	m_saved_chidren				= object->children;
	CSE_ALifeTraderAbstract		*inventory_owner = smart_cast<CSE_ALifeTraderAbstract*>(object);
	if (inventory_owner) {
		m_saved_chidren.erase	(
			std::remove_if(
				m_saved_chidren.begin(),
				m_saved_chidren.end(),
				remove_non_savable_predicate(&server())
			),
			m_saved_chidren.end()
		);
	}

	server().Perform_destroy	(object,net_flags(TRUE,TRUE));
	VERIFY						(object->children.empty());

	_OBJECT_ID					object_id = object->ID;
	object->ID					= server().PerformIDgen(object_id);

#ifdef DEBUG
	if (psAI_Flags.test(aiALife))
		Msg						("[LSS] Destroying object [%s][%s][%d]",object->name_replace(),*object->s_name,object->ID);
#endif

	object->add_offline			(m_saved_chidren,update_registries);
}

void CALifeSwitchManager::switch_online(CSE_ALifeDynamicObject *object)
{
	PROF_EVENT("ALife/switch_online");
#ifdef DEBUG
	Msg("[LSS][%d] Going online [%d][%s][%d] ([%f][%f][%f] : [%f][%f][%f]), on '%s'",Device.dwFrame,Device.dwTimeGlobal,object->name_replace(), object->ID,VPUSH(graph().actor()->o_Position),VPUSH(object->o_Position), "*SERVER*");
#endif
	object->switch_online		();
}

void CALifeSwitchManager::switch_offline(CSE_ALifeDynamicObject *object)
{
	PROF_EVENT("ALife/switch_offline");
#ifdef DEBUG
		Msg("[LSS][%d] Going offline [%d][%s][%d] ([%f][%f][%f] : [%f][%f][%f]), on '%s'",Device.dwFrame,Device.dwTimeGlobal,object->name_replace(), object->ID,VPUSH(graph().actor()->o_Position),VPUSH(object->o_Position), "*SERVER*");
#endif
	object->switch_offline			();
}

bool CALifeSwitchManager::synchronize_location(CSE_ALifeDynamicObject *I)
{
	PROF_EVENT("ALife/synchronize_location");
#ifdef DEBUG
	VERIFY3					(ai().level_graph().level_id() == ai().game_graph().vertex(I->m_tGraphID)->level_id(),*I->s_name,I->name_replace());
	if (!I->children.empty()) {
		u32					size = (u32)I->children.size();
		ALife::_OBJECT_ID	*test = (ALife::_OBJECT_ID*)_alloca(size*sizeof(ALife::_OBJECT_ID));
		Memory.mem_copy		(test,&*I->children.begin(),size*sizeof(ALife::_OBJECT_ID));
		std::sort			(test,test + size);
		for (u32 i=1; i<size; ++i) {
			VERIFY3			(test[i - 1] != test[i],"Child is registered twice in the child list",(*I).name_replace());
		}
	}
#endif // DEBUG

	// check if we do not use ai locations
	if (!I->used_ai_locations())
		return				(true);

	// check if we are not attached
	if (0xffff != I->ID_Parent)
		return				(true);

	// check if we are not online and have an invalid level vertex id
	if	(!I->m_bOnline && !ai().level_graph().valid_vertex_id(I->m_tNodeID))
		return				(true);

	return					((*I).synchronize_location());
}

void CALifeSwitchManager::try_switch_online	(CSE_ALifeDynamicObject	*I)
{
	// so, the object is offline
	// checking if the object is not attached
	if (0xffff != I->ID_Parent) {
		// so, object is attached
		// checking if parent is offline too
		return;
	}
	PROF_EVENT("ALife/try_switch_online");

	VERIFY2						(
		(
			ai().game_graph().vertex(I->m_tGraphID)->level_id()
			!=
			ai().level_graph().level_id()
		) ||
		!Level().Objects.net_Find(I->ID) ||
		Level().Objects.dump_all_objects(),
		make_string<const char*>("frame [%d] time [%d] object [%s] with id [%d] is offline, but is on the level",Device.dwFrame,Device.dwTimeGlobal,I->name_replace(),I->ID)
	);

	I->try_switch_online		();

	if (!I->m_bOnline && !I->keep_saved_data_anyway())
		I->clear_client_data();
}

void CALifeSwitchManager::try_switch_offline(CSE_ALifeDynamicObject* I)
{
	PROF_EVENT("ALife/try_switch_offline");
	// checking if the object is not attached
	if (0xffff != I->ID_Parent)
	{
		return;
	}

	I->try_switch_offline();
}

void CALifeSwitchManager::switch_object	(CSE_ALifeDynamicObject	*I)
{
	if (I->redundant())
	{
		release				(I);
		return;
	}

	if (!synchronize_location(I))
		return;

	if (I->m_bOnline)
		try_switch_offline	(I);
	else
		try_switch_online	(I);

	if (I->redundant())
		release				(I);
}
