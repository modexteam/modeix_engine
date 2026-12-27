#include "stdafx.h"

#include "../../xrEngine/Render.h"
#include "../../xrEngine/IRenderable.h"
#include "../../xrEngine/IGame_Persistent.h"
#include "../../xrEngine/Environment.h"
#include "../../xrEngine/CustomHUD.h"
#include "../../xrEngine/xr_object.h"

#include "FBasicVisual.h"
#include "CHudInitializer.h"
#include "SkeletonCustom.h"
#include "SkeletonX.h"
#include "FSkinned.h"
#include "xrRender_console.h"
#include "FHierrarhyVisual.h"
#include "../../xrEngine/Engine.h"
using namespace		R_dsgraph;

extern float		r_ssaDISCARD;
extern float		r_ssaDONTSORT;
extern float		r_ssaHZBvsTEX;
extern float		r_ssaGLOD_start,	r_ssaGLOD_end;

ICF float calcLOD	(float ssa/*fDistSq*/, float R)
{
	return			_sqrt(clampr((ssa - r_ssaGLOD_end)/(r_ssaGLOD_start-r_ssaGLOD_end),0.f,1.f));
}

// ALPHA
void __fastcall sorted_L1		(mapSorted_Node *N)
{
	//PROF_EVENT("sorted_L1");
	VERIFY (N);
	dxRender_Visual *V				= N->val.pVisual;
	VERIFY (V && V->shader._get());
	RCache.set_Element(N->val.se);
	RCache.set_xform_world(N->val.Matrix);
	RImplementation.apply_object(N->val.pObject);
	RImplementation.apply_lmaterial	();
	V->Render(calcLOD(N->key, V->vis.sphere.R));
}

void R_dsgraph_structure::r_dsgraph_render_graph(u32 _priority, bool _clear)
{
	PROF_EVENT("r_dsgraph_render_graph");
	//GPU_EVENT(r_dsgraph_render_graph);
	CScopeTimer Timer(Device.Statistic->RenderDUMP);

	// **************************************************** NORMAL
	// Perform sorting based on ScreenSpaceArea
	// Sorting by SSA and changes minimizations
	{
		RCache.set_xform_world			(Fidentity);

		// Render several passes
		PROF_EVENT("NORMAL_SHADER_PASSES");
		for ( u32 iPass = 0; iPass<SHADER_PASSES_MAX; ++iPass)
		{
			//mapNormalVS&	vs				= mapNormal	[_priority];
			mapNormalVS&	vs				= mapNormalPasses[_priority][iPass];
			for (mapNormalVS::TNode& Nvs : vs)
			{
				RCache.set_VS					(Nvs.key);

#ifdef USE_DX11
				//	GS setup
				mapNormalGS&		gs			= Nvs.val;
				for (mapNormalGS::TNode& Ngs : gs)
				{
					RCache.set_GS					(Ngs.key);	

					mapNormalPS&		ps			= Ngs.val;
#else //USE_DX11
					mapNormalPS&		ps			= Nvs.val;
#endif
					for (mapNormalPS::TNode& Nps : ps)
					{
						RCache.set_PS					(Nps.key);	
#ifdef USE_DX11
						mapNormalCS&		cs			= Nps.val.mapCS;
						RCache.set_HS(Nps.val.hs);
						RCache.set_DS(Nps.val.ds);
#else //USE_DX11
						mapNormalCS&		cs			= Nps.val;
#endif
						for (mapNormalCS::TNode& Ncs : cs)
						{
							RCache.set_Constants			(Ncs.key);

							mapNormalStates&	states		= Ncs.val;
							for (mapNormalStates::TNode& Nstate : states)
							{
								RCache.set_States					(Nstate.key);

								mapNormalTextures&		tex			= Nstate.val;
								for (mapNormalTextures::TNode& Ntex : tex)
								{
									RCache.set_Textures					(Ntex.key);
									RImplementation.apply_lmaterial		();

									mapNormalItems&				items	= Ntex.val;
									for (_NormalItem& Ni : items)
									{
										float LOD = calcLOD(Ni.ssa, Ni.pVisual->vis.sphere.R);
#ifdef USE_DX11
										RCache.LOD.set_LOD(LOD);
#endif
										Ni.pVisual->Render(LOD);
									}if(_clear)items.clear();
								}if(_clear) tex.clear();
							}if(_clear) states.clear();
						}if(_clear) cs.clear();

					}if(_clear) ps.clear();
#ifdef USE_DX11
				}if(_clear) gs.clear();
#endif //USE_DX11
			}if(_clear) vs.clear();
		}
	}

	// **************************************************** MATRIX
	// Perform sorting based on ScreenSpaceArea
	// Sorting by SSA and changes minimizations
	// Render several passes
	PROF_EVENT("MATRIX_SHADER_PASSES");
	for ( u32 iPass = 0; iPass<SHADER_PASSES_MAX; ++iPass)
	{
		//mapMatrixVS&	vs				= mapMatrix	[_priority];
		mapMatrixVS&	vs				= mapMatrixPasses[_priority][iPass];
		for (mapMatrixVS::TNode& Nvs : vs)
		{
			RCache.set_VS					(Nvs.key);	

#ifdef USE_DX11
			mapMatrixGS&		gs			= Nvs.val;
			for (mapMatrixGS::TNode& Ngs : gs)
			{
				RCache.set_GS					(Ngs.key);	

				mapMatrixPS&		ps			= Ngs.val;
#else //USE_DX11
				mapMatrixPS&		ps			= Nvs.val;
#endif
				for (mapMatrixPS::TNode& Nps : ps)
				{
					RCache.set_PS					(Nps.key);	
#ifdef USE_DX11
					mapMatrixCS&		cs			= Nps.val.mapCS;
					RCache.set_HS(Nps.val.hs);
					RCache.set_DS(Nps.val.ds);
#else
					mapMatrixCS&		cs			= Nps.val;
#endif
					for (mapMatrixCS::TNode& Ncs : cs)
					{
						RCache.set_Constants			(Ncs.key);

						mapMatrixStates&	states		= Ncs.val;
						for (mapMatrixStates::TNode& Nstate : states)
						{
							RCache.set_States					(Nstate.key);

							mapMatrixTextures&		tex			= Nstate.val;
							for (mapMatrixTextures::TNode& Ntex : tex)
							{
								RCache.set_Textures					(Ntex.key);
								RImplementation.apply_lmaterial		();

								mapMatrixItems&				items	= Ntex.val;
								for (_MatrixItem& Ni : items)
								{
									if (Ni.pVisual->shader == nullptr)
									{
										continue;
									}
									RCache.set_xform_world(Ni.Matrix);
									RImplementation.apply_object(Ni.pObject);
									RImplementation.apply_lmaterial();

									float LOD = calcLOD(Ni.ssa, Ni.pVisual->vis.sphere.R);
#ifdef USE_DX11
									RCache.LOD.set_LOD(LOD);
#endif
                                    if (ps_r_crowd_lod && Ni.pVisual->Type == MT_SKELETON_GEOMDEF_PM)
                                        static_cast<CSkeletonX_PM*>(Ni.pVisual)->RenderWorld(LOD, Ni.Matrix);
                                    else
                                        Ni.pVisual->Render(LOD);
								}if(_clear)items.clear();
							}if(_clear) tex.clear();
						}if(_clear) states.clear();
					}if(_clear) cs.clear();
				}if(_clear) ps.clear();
#ifdef USE_DX11
			}if(_clear) gs.clear();
#endif //USE_DX11
		}if(_clear) vs.clear();
	}
}

//////////////////////////////////////////////////////////////////////////
// HUD render
void R_dsgraph_structure::r_dsgraph_render_hud	()
{
	PROF_EVENT("r_dsgraph_render_hud");
	CHudInitializer initalizer(true);

	// Rendering
	rmNear						();
	mapHUD.traverseLR			(sorted_L1);
	mapHUD.clear				();

#if	RENDER==R_R1
	if (g_hud && g_hud->RenderActiveItemUIQuery())
		r_dsgraph_render_hud_ui						();				// hud ui
#endif

	rmNormal					();
}

void R_dsgraph_structure::r_dsgraph_render_hud_ui()
{
	PROF_EVENT("r_dsgraph_render_hud_ui");
	VERIFY(g_hud && g_hud->RenderActiveItemUIQuery());

	CHudInitializer initalizer(true);

#if	RENDER==R_R2
	// Targets, use accumulator for temporary storage
	const ref_rt	rt_null;
	RCache.set_RT(0,	1);
	RCache.set_RT(0,	2);
	RImplementation.Target->u_setrt(RImplementation.Target->rt_ui_pda, rt_null, rt_null, RDepth);

CHK_DX(RDevice->Clear(0L, nullptr, D3DCLEAR_TARGET, color_rgba(0, 0, 0, 0), 1.0f, 0L));
#endif

	rmNear						();
	g_hud->RenderActiveItemUI	();
	rmNormal					();
}

//////////////////////////////////////////////////////////////////////////
// strict-sorted render
void	R_dsgraph_structure::r_dsgraph_render_sorted	(bool render_hud)
{
	PROF_EVENT("r_dsgraph_render_sorted");
	// Rendering
	// Sorted (back to front)

	mapSorted.traverseRL	(sorted_L1);
	mapSorted.clear			();

	if (render_hud) {
		r_dsgraph_render_sorted_hud();
	}
}

void R_dsgraph_structure::r_dsgraph_render_sorted_hud()
{
	PROF_EVENT("r_dsgraph_render_sorted_hud");

	CHudInitializer initalizer(true);

	rmNear();
	mapHUDSorted.traverseRL(sorted_L1);
	mapHUDSorted.clear();
	rmNormal();
}

//////////////////////////////////////////////////////////////////////////
// strict-sorted render
void	R_dsgraph_structure::r_dsgraph_render_emissive	()
{
	PROF_EVENT("r_dsgraph_render_emissive");
#if	RENDER!=R_R1
	// Rendering
	// Sorted (back to front)

	mapEmissive.traverseLR	(sorted_L1);
	mapEmissive.clear		();

	//	HACK: Calculate this only once
	CHudInitializer initalizer(true);

	rmNear();
	mapHUDEmissive.traverseLR(sorted_L1);
	mapHUDEmissive.clear();
	rmNormal();
#endif
}
// strict-sorted render
void	R_dsgraph_structure::r_dsgraph_render_scope	()
{
#if	RENDER==R_R4
	GPU_EVENT(SCOPE_BUFFER_RENDER);
	{
		GPU_EVENT(ZBUFFER_COPY);
		RCache.set_ZB(NULL);

		ID3D11Resource* res{};
		RDepth->GetResource(&res);

		RContext->CopyResource(RImplementation.Target->rt_Position->pSurface, res);
		_RELEASE(res);
	}

	RImplementation.Target->u_setrt(NULL, NULL, RDepth);
	CHudInitializer initalizer(true);

	mapHUDScopeMask.traverseLR(sorted_L1);
	mapHUDScopeMask.clear();
#endif
}

//////////////////////////////////////////////////////////////////////////
// strict-sorted render
void	R_dsgraph_structure::r_dsgraph_render_wmarks	()
{
	PROF_EVENT("r_dsgraph_render_wmarks");
#if	RENDER!=R_R1
	// Sorted (back to front)
	mapWmark.traverseLR	(sorted_L1);
	mapWmark.clear		();
#endif
}

//////////////////////////////////////////////////////////////////////////
// strict-sorted render
void	R_dsgraph_structure::r_dsgraph_render_distort	()
{
	PROF_EVENT("r_dsgraph_render_distort");
	// Sorted (back to front)
	mapDistort.traverseRL	(sorted_L1);
	mapDistort.clear		();

	//	HACK: Calculate this only once
	CHudInitializer initalizer(true);

	rmNear();
	mapHUDDistort.traverseLR(sorted_L1);
	mapHUDDistort.clear();
	rmNormal();
}

//////////////////////////////////////////////////////////////////////////
// sub-space rendering - shortcut to render with frustum extracted from matrix
void	R_dsgraph_structure::r_dsgraph_render_subspace	(IRender_Sector* _sector, Fmatrix& mCombined, Fvector& _cop, BOOL _dynamic, BOOL _precise_portals, CObject* O)
{
	if(!_sector) return;
	CFrustum	temp;
	temp.CreateFromMatrix			(mCombined,	FRUSTUM_P_ALL &(~FRUSTUM_P_NEAR));
	r_dsgraph_render_subspace		(_sector,&temp,mCombined,_cop,_dynamic,_precise_portals, O);
}

// sub-space rendering - main procedure
void	R_dsgraph_structure::r_dsgraph_render_subspace	(IRender_Sector* _sector, CFrustum* _frustum, Fmatrix& mCombined, Fvector& _cop, BOOL _dynamic, BOOL _precise_portals, CObject* O)
{
	PROF_EVENT("r_dsgraph_render_subspace")
	VERIFY							(_sector);
	RImplementation.marker			++;			// !!! critical here

	// Save and build new frustum, disable HOM
	CFrustum	ViewSave			= ViewBase;
	ViewBase						= *_frustum;
	View							= &ViewBase;

	if (_precise_portals && RImplementation.rmPortals)		{
		PROF_EVENT("precise_portals")
		// Check if camera is too near to some portal - if so force DualRender
		Fvector box_radius;		box_radius.set	(EPS_L*20,EPS_L*20,EPS_L*20);
		RImplementation.Sectors_xrc.box_options	(CDB::OPT_FULL_TEST);
		RImplementation.Sectors_xrc.box_query	(RImplementation.rmPortals,_cop,box_radius);
		for (int K=0; K<RImplementation.Sectors_xrc.r_count(); K++)
		{
			CPortal*	pPortal		= (CPortal*) RImplementation.Portals[RImplementation.rmPortals->get_tris()[RImplementation.Sectors_xrc.r_begin()[K].id].dummy];
			pPortal->bDualRender	= TRUE;
		}
	}

	// Traverse sector/portal structure
	PortalTraverser.traverse		( _sector, ViewBase, _cop, mCombined, 0 );
	{
		PROF_EVENT("add_static")
	// Determine visibility for static geometry hierrarhy
	for (u32 s_it=0; s_it<PortalTraverser.r_sectors.size(); s_it++)
	{
		CSector*	sector		= (CSector*)PortalTraverser.r_sectors[s_it];
		dxRender_Visual*	root	= sector->root();
		for (u32 v_it=0; v_it<sector->r_frustums.size(); v_it++)	{
			set_Frustum			(&(sector->r_frustums[v_it]));
			add_Geometry		(root);
			}
		}
	}

	if (_dynamic)
	{
		PROF_EVENT("add_dynamic")
		set_Object						(0);

		// Traverse object database
		g_SpatialSpace->q_frustum
			(
			lstRenderables,
			ISpatial_DB::O_ORDERED,
			STYPE_RENDERABLE + STYPE_RENDERABLESHADOW,
			ViewBase
			);

		// Determine visibility for dynamic part of scene
		for (u32 o_it=0; o_it<lstRenderables.size(); o_it++)
		{
			ISpatial*	spatial		= lstRenderables[o_it].get();
			CSector*	sector		= (CSector*)spatial->spatial.sector;
			if	(0==sector)										continue;	// disassociated from S/P structure
			if	(PortalTraverser.i_marker != sector->r_marker)	continue;	// inactive (untouched) sector
			for (u32 v_it=0; v_it<sector->r_frustums.size(); v_it++)
			{
				set_Frustum			(&(sector->r_frustums[v_it]));
				if (!View->testSphere_dirty(spatial->spatial.sphere.P,spatial->spatial.sphere.R))	continue;

				// renderable
				IRenderable*	renderable		= spatial->dcast_Renderable	();
				if (0==renderable)				continue;					// unknown, but renderable object (r1_glow???)
#if RENDER!=R_R1
				if(Device.vCameraPosition.distance_to_sqr(renderable->renderable.xform.c)<=10000.f)
				{
					CKinematics* pKin = (CKinematics*)renderable->renderable.visual;
					if(pKin)
					{
						if(spatial->spatial.type&STYPE_RENDERABLESHADOW)
						{
							pKin->CalculateBones(TRUE);
						}
						if(spatial->spatial.type&STYPE_RENDERABLE)
						{
							if(0==ViewSave.testSphere_dirty(spatial->spatial.sphere.P, spatial->spatial.sphere.R))
							{
								pKin->CalculateBones(TRUE);
							}
						}
					}
				}
#endif
				if(O && O->dcast_Renderable()==renderable) continue;

				renderable->renderable_Render	();
			}
		}
	}

	// Restore
	ViewBase						= ViewSave;
	View							= 0;
}

#include "FHierrarhyVisual.h"
#include "SkeletonCustom.h"
#include "SkeletonX.h"
#include "FHierrarhyVisual.h"
#include "../../xrEngine/Engine.h"
#include "../../xrEngine/Fmesh.h"
#include "FLOD.h"

void	R_dsgraph_structure::r_dsgraph_render_R1_box	(IRender_Sector* _S, Fbox& BB, int sh)
{
	CSector*	S			= (CSector*)_S;
	lstVisuals.clear		();
	lstVisuals.push_back	(S->root());
	
	for (u32 test=0; test<lstVisuals.size(); test++)
	{
		dxRender_Visual*	V		= 	lstVisuals[test];
		
		// Visual is 100% visible - simply add it
		xr_vector<dxRender_Visual*>::iterator I,E;	// it may be usefull for 'hierrarhy' visuals
		
		switch (V->Type) {
		case MT_HIERRARHY:
			{
				// Add all children
				FHierrarhyVisual* pV = (FHierrarhyVisual*)V;
				I = pV->children.begin	();
				E = pV->children.end		();
				for (; I!=E; I++)		{
					dxRender_Visual* T			= *I;
					if (BB.intersect(T->vis.box))	lstVisuals.push_back(T);
				}
			}
			break;
		case MT_SKELETON_ANIM:
		case MT_SKELETON_RIGID:
			{
				// Add all children	(s)
				CKinematics * pV		= (CKinematics*)V;
				pV->CalculateBones		(TRUE);
				I = pV->children.begin	();
				E = pV->children.end		();
				for (; I!=E; I++)		{
					dxRender_Visual* T				= *I;
					if (BB.intersect(T->vis.box))	lstVisuals.push_back(T);
				}
			}
			break;
		case MT_LOD:
			{
				FLOD		* pV		=	(FLOD*) V;
				I = pV->children.begin		();
				E = pV->children.end		();
				for (; I!=E; I++)		{
					dxRender_Visual* T				= *I;
					if (BB.intersect(T->vis.box))	lstVisuals.push_back(T);
				}
			}
			break;
		default:
			{
				// Renderable visual
				ShaderElement* E_	= V->shader->E[sh]._get();
				if (E_ && !(E_->flags.bDistort))
				{
					for (u32 pass=0; pass<E_->passes.size(); pass++)
					{
						RCache.set_Element			(E_,pass);
						V->Render					(-1.f);
					}
				}
			}
			break;
		}
	}
}


bool R_dsgraph_structure::RenderItemPreviewVisual(dxRender_Visual* visual, u32 lighting)
{
    switch (visual->getType())
    {
    case MT_SKELETON_ANIM:
    case MT_SKELETON_RIGID:
        if (auto* kinematics = visual->dcast_PKinematics())
            kinematics->CalculateBones();
        [[fallthrough]];
    case MT_HIERRARHY:
        {
            bool drawn = false;
            for (auto* child : static_cast<FHierrarhyVisual*>(visual)->children)
                drawn = RenderItemPreviewVisual(child, lighting) || drawn;
            return drawn;
        }
    default:
        break;
    }

    if (!visual->shader._get())
        return false;
    const auto* element = visual->shader->E[0]._get();
    if (!element || element->passes.empty())
        return false;
    const auto* textures = element->passes[0]->T._get();
    if (!textures || textures->empty() || !textures->front().second._get())
        return false;
    const shared_str name = textures->front().second->cName;
    if (!*name || !strncmp(*name, "$user$", 6))
        return false; // Skip live screens and other scene-dependent layers.

    const auto* skin = dynamic_cast<const CSkeletonX*>(visual);
    if (!skin && visual->getType() != MT_NORMAL && visual->getType() != MT_PROGRESSIVE)
        return false;
    const int skinning = skin ? skin->PreviewSkinningMode() : -1;
    static constexpr const char* presets[] = {"item_inspect_unlit", "item_inspect", "item_inspect_studio"};
    auto& material = itemPreviewMaterials[lighting][{skinning, name}];
    if (!material._get())
    {
        const int previousSkinning = Engine.External.GetSkinningMode();
        Engine.External.SetSkinningMode(skinning);
        material.create(presets[lighting], *name);
        Engine.External.SetSkinningMode(previousSkinning);
    }
    if (!material._get() || !material->E[0]._get())
        return false;
    const Fmatrix world = RCache.get_xform_world();
    RCache.set_Element(material->E[0]);
    RCache.set_CullMode(CULL_NONE);
    visual->Render(1.f);
    RCache.set_xform_world(world); // Rigid skinned meshes can change it.
    return true;
}

void* R_dsgraph_structure::ItemPreviewTextureForEditor() const
{
    if (!itemPreviewColor._get()) return nullptr;
#ifdef USE_DX11
    return itemPreviewColor->pTexture ? itemPreviewColor->pTexture->get_SRView() : nullptr;
#else
    return itemPreviewColor->pSurface;
#endif
}

#if defined(DEBUG) && !defined(_EDITOR)
void* R_dsgraph_structure::IconAtlasForEditor(LPCSTR atlas, u32& width, u32& height)
{
    if (!atlas || !*atlas) return nullptr;
    string_path file;
    if (!FS.exist(file, "$game_textures$", atlas, ".dds")) return nullptr;
    if (!iconEditorAtlas._get() || _stricmp(*iconEditorAtlas->cName, atlas))
        iconEditorAtlas.create(atlas);
    if (!iconEditorAtlas._get()) return nullptr;
    if (!iconEditorAtlas->pSurface) iconEditorAtlas->Load();
    if (!iconEditorAtlas->pSurface) return nullptr;
    width = iconEditorAtlas->get_Width();
    height = iconEditorAtlas->get_Height();
#ifdef USE_DX11
    return iconEditorAtlas->get_SRView();
#else
    return iconEditorAtlas->pSurface;
#endif
}
#endif

u32 R_dsgraph_structure::ItemInspectResolution() const
{
    extern int ps_item_inspect_resolution;
    return u32(ps_item_inspect_resolution);
}

bool R_dsgraph_structure::RenderItemPreview(IRenderVisual* model, const Fmatrix& rotation, float zoom,
    float aspect, IRenderVisual* attachment, const Fmatrix* attachmentTransform, ItemPreviewScene scene)
{
    return RenderItemPreviewTarget(model, rotation, zoom, aspect, attachment, attachmentTransform,
        scene, scene == ItemPreviewScene::Inspect ? itemInspectColor : itemPreviewColor, false);
}

LPCSTR R_dsgraph_structure::PrepareInventoryIcon(LPCSTR model, LPCSTR section, int aspectBucket)
{
    using namespace InventoryIconPolicy;
    if (!model || !*model || !section || !*section || aspectBucket < MinAspect || aspectBucket > MaxAspect)
        return nullptr;
    InventoryIconTile* destination = nullptr;
    for (auto& tile : inventoryIcons)
    {
        if (tile.model.size() && tile.aspectBucket == aspectBucket && !xr_strcmp(*tile.model, model) && !xr_strcmp(*tile.section, section))
        {
            tile.lastUse = Device.dwFrame;
            if (tile.unavailable) return nullptr;
            if (tile.ready && tile.color._get() && tile.color->pRT)
                return *tile.color->cName;
            destination = &tile;
            break;
        }
        if (!destination || PreferCandidate(!tile.model.size(), tile.lastUse,
            !destination->model.size(), destination->lastUse, Device.dwFrame))
            destination = &tile;
    }
    // Never overwrite a tile promised to another cell earlier in this frame.
    if (!destination || !CanReuse(destination->ready, destination->lastUse, Device.dwFrame))
        return nullptr;
    if (inventoryIconBudgetFrame != Device.dwFrame)
    {
        inventoryIconBudgetFrame = Device.dwFrame;
        inventoryIconJobs = 0;
    }
    if (inventoryIconJobs >= JobsPerFrame)
        return nullptr;
    ++inventoryIconJobs;
    destination->model = model;
    destination->section = section;
    destination->aspectBucket = aspectBucket;
    destination->lastUse = Device.dwFrame;
    destination->ready = false;
    destination->unavailable = true;
    string_path path;
    if (!FS.exist(path, "$game_meshes$", model) && !FS.exist(path, "$game_meshes$", model, ".ogf"))
        return nullptr;
    auto* visual = ::Render->model_Create(model);
    if (!visual)
        return nullptr;
    if (auto* skeleton = visual->dcast_PKinematics())
        skeleton->CalculateBones(TRUE);
    auto box = visual->getVisData().box;
    if (!box.is_valid() || !std::isfinite(box.max.x - box.min.x) ||
        !std::isfinite(box.max.y - box.min.y) || !std::isfinite(box.max.z - box.min.z))
    {
        ::Render->model_Delete(visual);
        return nullptr;
    }
    if (!destination->color._get())
    {
        string64 name;
        xr_sprintf(name, "$user$inventory_icon_%u", u32(destination - inventoryIcons));
#ifdef USE_DX11
        destination->color.create(name, TileSize, TileSize, DxgiFormat::DXGI_FORMAT_R8G8B8A8_UNORM);
#else
        destination->color.create(name, TileSize, TileSize, D3DFMT_A8R8G8B8);
#endif
    }
    const float aspect = float(aspectBucket) / AspectScale;
    Fmatrix rotation;
    if (pSettings->line_exist(section, "ui3d_icon_rotation"))
    {
        const auto angles = pSettings->r_fvector3(section, "ui3d_icon_rotation");
        rotation.setHPB(deg2rad(angles.x), deg2rad(angles.y), deg2rad(angles.z));
    }
    else
    {
        const auto axes = Orient(box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z,
            aspect, READ_IF_EXISTS(pSettings, r_s32, section, "ui3d_icon_up_axis", -1));
        Fvector basis[3];
        basis[axes.across].set(1.f, 0.f, 0.f);
        basis[axes.up].set(0.f, 1.f, 0.f);
        basis[axes.depth].set(0.f, 0.f, -1.f);
        Fvector normal;
        normal.crossproduct(basis[1], basis[2]);
        if (basis[0].dotproduct(normal) < 0.f)
            basis[axes.across].invert(); // Keep up and front unchanged; avoid mirroring the mesh.
        Fmatrix pose, tilt;
        pose.identity();
        pose.i = basis[0]; pose.j = basis[1]; pose.k = basis[2];
        tilt.setHPB(deg2rad(16.f), deg2rad(11.f), 0.f);
        rotation.mul_43(tilt, pose);
    }
    destination->ready = destination->color._get() && RenderItemPreviewTarget(visual, rotation,
        1.f, aspect, nullptr, nullptr, ItemPreviewScene::Inspect, destination->color, true);
    destination->unavailable = !destination->ready;
    ::Render->model_Delete(visual);
    return destination->ready ? *destination->color->cName : nullptr;
}

bool R_dsgraph_structure::RenderItemPreviewTarget(IRenderVisual* model, const Fmatrix& rotation, float zoom,
    float aspect, IRenderVisual* attachment, const Fmatrix* attachmentTransform, ItemPreviewScene scene,
    ref_rt& color, bool icon)
{
    extern u32 ps_item_inspect_lighting, ps_actor_preview_lighting;
    const auto preset = scene == ItemPreviewScene::Actor ? ps_actor_preview_lighting : ps_item_inspect_lighting;
    const u32 lighting = preset <= 2 ? preset : 1;
    const bool transparentBackground = scene == ItemPreviewScene::Inspect;
    const bool black = scene == ItemPreviewScene::Actor;
    if (!model)
        return false;
    const bool inspect = scene == ItemPreviewScene::Inspect && !icon;
    const u32 width = icon ? InventoryIconPolicy::TileSize : inspect ? ItemInspectResolution() : 720;
    const u32 height = icon ? InventoryIconPolicy::TileSize : inspect ? width : 360;
    auto& depth = icon ? inventoryIconDepth : inspect ? itemInspectDepth : itemPreviewDepth;
    const auto* colorName = inspect ? "$user$item_inspect_hq" : "$user$item_inspect";
#ifdef USE_DX11
    const auto* depthName = icon ? "$user$inventory_icon_depth" : inspect ? "$user$item_inspect_hq_depth" : "$user$item_inspect_depth";
#endif
    if (inspect && color._get() && color->dwWidth != width)
    {
        color.destroy();
#ifdef USE_DX11
        depth.destroy();
#else
        _RELEASE(depth);
#endif
    }
#ifdef USE_DX11
    if (!color._get())
        color.create(colorName, width, height, DxgiFormat::DXGI_FORMAT_R8G8B8A8_UNORM);
    if (!depth._get())
        depth.create(depthName, width, height, DxgiFormat::DXGI_FORMAT_R24G8_TYPELESS);
    if (!depth._get() || !depth->pZRT)
        return false;
#else
    if (!color._get())
        color.create(colorName, width, height, D3DFMT_A8R8G8B8);
    if (!depth && FAILED(RDevice->CreateDepthStencilSurface(width, height, D3DFMT_D24S8,
        D3DMULTISAMPLE_NONE, 0, TRUE, &depth, nullptr)))
        return false;
#endif
    if (!color._get() || !color->pRT)
        return false;
    const Fmatrix oldWorld = RCache.get_xform_world();
    const Fmatrix oldView = RCache.get_xform_view();
    const Fmatrix oldProjection = RCache.get_xform_project();
    const u32 oldCull = RCache.get_CullMode();
    auto* oldDepth = RCache.get_ZB();
    auto* oldColor = RCache.get_RT();
    RCache.set_Textures(&itemPreviewEmptyTextures);
    RCache.set_ZB(nullptr);
    ID3DRenderTargetView* otherTargets[3];
    for (u32 i = 1; i < 4; ++i)
    {
        otherTargets[i - 1] = RCache.get_RT(i);
        if (otherTargets[i - 1])
            RCache.set_RT(nullptr, i);
    }
#ifdef USE_DX11
    D3D_VIEWPORT oldViewport{};
    UINT viewportCount = 1;
    RContext->RSGetViewports(&viewportCount, &oldViewport);
    RCache.set_RT(color->pRT);
    RCache.set_ZB(depth->pZRT);
    const D3D_VIEWPORT viewport{0.f, 0.f, float(width), float(height), 0.f, 1.f};
    RContext->RSSetViewports(1, &viewport);
    const float background[] = {black ? 0.f : .035f, black ? 0.f : .038f, black ? 0.f : .028f, transparentBackground ? 0.f : 1.f};
    RContext->ClearRenderTargetView(color->pRT, background);
    RContext->ClearDepthStencilView(depth->pZRT, D3D_CLEAR_DEPTH, 1.f, 0);
#else
    D3DVIEWPORT9 oldViewport{};
    CHK_DX(RDevice->GetViewport(&oldViewport));
    RCache.set_RT(color->pRT);
    RCache.set_ZB(depth);
    const D3DVIEWPORT9 viewport{0, 0, width, height, 0.f, 1.f};
    CHK_DX(RDevice->SetViewport(&viewport));
    CHK_DX(RDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_ARGB(transparentBackground ? 0 : 255, black ? 0 : 9, black ? 0 : 10, black ? 0 : 7), 1.f, 0));
#endif
    Fmatrix world = rotation, projection;
    if (icon)
    {
        Fbox bounds;
        bounds.xform(model->getVisData().box, rotation);
        const auto view = InventoryIconPolicy::FitFrame(_max(.001f, bounds.max.x - bounds.min.x),
            _max(.001f, bounds.max.y - bounds.min.y), aspect);
        world.c.set(-.5f * (bounds.min.x + bounds.max.x), -.5f * (bounds.min.y + bounds.max.y),
            .02f - bounds.min.z);
        projection.build_projection_ortho(view.width, view.height, .01f, bounds.max.z - bounds.min.z + .03f);
    }
    else
    {
        const auto& sphere = model->getVisData().sphere;
        const float radius = _max(sphere.R, 0.01f);
        const float distance = radius * (3.5f / zoom);
        world.transform_dir(world.c, sphere.P);
        world.c.invert();
        world.c.z += distance;
        projection.build_projection(deg2rad(40.f), aspect, radius * 0.03f, distance + 2.f * radius);
    }
    RCache.set_Scissor(nullptr);
    RCache.set_xform_world(world);
    RCache.set_xform_view(Fidentity);
    RCache.set_xform_project(projection);
    const bool drawn = RenderItemPreviewVisual(static_cast<dxRender_Visual*>(model), lighting);
    if (attachment && attachmentTransform)
    {
        Fmatrix attachedWorld;
        attachedWorld.mul_43(world, *attachmentTransform);
        RCache.set_xform_world(attachedWorld);
        RenderItemPreviewVisual(static_cast<dxRender_Visual*>(attachment), lighting);
    }

    RCache.set_ZB(nullptr);
    RCache.set_RT(oldColor);
    RCache.set_ZB(oldDepth);
    for (u32 i = 1; i < 4; ++i)
        if (otherTargets[i - 1])
            RCache.set_RT(otherTargets[i - 1], i);
#ifdef USE_DX11
    if (viewportCount)
        RContext->RSSetViewports(1, &oldViewport);
#else
    CHK_DX(RDevice->SetViewport(&oldViewport));
#endif
    RCache.set_xform_world(oldWorld);
    RCache.set_xform_view(oldView);
    RCache.set_xform_project(oldProjection);
    RCache.set_CullMode(oldCull);
    return !icon || drawn;
}
