#include "stdafx.h"
#include "../../../../../xrServerEntities/xrServer_Objects_ALife.h"

void ESceneShapeTool::CreateControls()
{
	inherited::CreateDefaultControls(estDefault);
    AddControl		(new TUI_ControlShapeAdd(estDefault,etaAdd,	this));
    pForm = new UIShapeTool();
    ((UIShapeTool*)pForm)->Tool = this;
}


void ESceneShapeTool::RemoveControls()
{
	inherited::RemoveControls();
}


CCustomObject* ESceneShapeTool::CreateObject(LPVOID data, LPCSTR name)
{
	CCustomObject* O	= new CEditShape(data,name);
    O->FParentTools		= this;
    return O;
}

void ESceneShapeTool::OnEditLevelBounds(bool recalc)
{
    ObjectList::iterator it = m_Objects.begin();
    ObjectList::iterator it_e = m_Objects.end();


    CEditShape* level_shape = NULL;
    
    for(; it!=it_e; ++it)
    {
    	CEditShape* es = smart_cast<CEditShape*>(*it);
        R_ASSERT(es);
        if(es->m_shape_type==eShapeLevelBound)
        {
         	level_shape = es;
        	break;
        }
    }
    bool b_recalc = recalc || (level_shape==NULL);
    
	if(!level_shape)    
    {
		level_shape 			= smart_cast<CEditShape*>(CreateObject(NULL, "level_bbox"));
        level_shape->m_shape_type=eShapeLevelBound;
    	Fmatrix 				M;	
        M.identity				();
    	level_shape->add_box	(M);

   		Scene->AppendObject		(level_shape);
    }

    if(b_recalc)
    {
        Fbox 	bg,br;
        Scene->GetBox(br,OBJCLASS_SCENEOBJECT);
        bool r1 = Scene->GetBox(bg,OBJCLASS_GROUP);
        if (r1) br.merge(bg);

        Fvector vec;
        br.getsize(vec);
        level_shape->FScale = vec;
//      level_shape->OnUpdateTransform();
//      level_shape->ApplyScale();
        
        br.getcenter(vec);
        level_shape->FPosition = vec;
        level_shape->UpdateTransform();
		
    }
}
void ESceneShapeTool::OnActivate()
{
	inherited::OnActivate();
	((UIShapeTool*)pForm)->EditLevelBound = false;
}

void ESceneShapeTool::OnDeactivate()
{
	inherited::OnDeactivate();
    ((UIShapeTool*)pForm)->EditLevelBound = false;
}

namespace
{
class InteriorBox final : public CEditShape
{
public:
    InteriorBox(LPVOID data, LPCSTR name) : CEditShape(data, name)
    {
        FClassID = OBJCLASS_INTERIOR;
        Fmatrix box;
        box.identity();
        add_box(box);
    }

    bool CanAttach() override { return false; }
    void FillProp(LPCSTR prefix, PropItemVec& items) override
    {
        // Expose ordinary name and transform properties, not the level-bound type.
        CCustomObject::FillProp(prefix, items);
    }

    void Render(int priority, bool strictB2F) override
    {
        const auto* tool = static_cast<const ESceneInteriorTool*>(FParentTools);
        SetDrawColor(tool->OutlineOnly() ? 0u : 0x30805CFFu, 0xFFAA91FFu);
        CEditShape::Render(priority, strictB2F);
    }

    bool ExportGame(SExportStreams* streams) override
    {
        const auto& scale = GetScale();
        if (shapes.size() != 1 || shapes.front().type != cfBox ||
            !(scale.x > EPS_S && scale.y > EPS_S && scale.z > EPS_S) || !_valid(scale))
        {
            ELog.DlgMsg(mtError, "Interior '%s' must have one box and finite positive dimensions.", GetName());
            return false;
        }

        CSE_Abstract* entity = g_SEFactoryManager->create_entity("space_restrictor");
        if (!entity || !entity->shape())
        {
            if (entity) g_SEFactoryManager->destroy_entity(entity);
            ELog.DlgMsg(mtError, "Cannot export interior '%s': space_restrictor factory or shape missing.", GetName());
            return false;
        }
        auto box = shapes.front();
        Fmatrix scaleMatrix;
        scaleMatrix.scale(scale);
        box.data.box.mulA_43(scaleMatrix);
        entity->shape()->assign_shapes(&box, 1);
        // Use existing spawn custom data; do not change the CoP packet layout.
        // Rendering volumes must not be validated as AI graph separators.
        if (auto* restrictor = smart_cast<CSE_ALifeSpaceRestrictor*>(entity))
            restrictor->m_flags.set(CSE_ALifeObject::flCheckForSeparator, FALSE);
        entity->m_ini_string = "[modeix_interior_v1]\r\npriority = 0\r\n";
        entity->set_name_replace(GetName());
        entity->position().set(GetPosition());
        entity->angle().set(GetRotation());
        NET_Packet packet;
        entity->Spawn_Write(packet, TRUE);
        g_SEFactoryManager->destroy_entity(entity);

        auto& output = streams->spawn;
        output.stream.open_chunk(output.chunk++);
        output.stream.w(packet.B.data, packet.B.count);
        output.stream.close_chunk();
        return true;
    }
};

class InteriorPanel final : public UIToolCustom
{
    ESceneInteriorTool& m_tool;
public:
    explicit InteriorPanel(ESceneInteriorTool& tool) : m_tool(tool) {}
    void Draw() override { m_tool.DrawInteriorPanel(); }
};
}

void ESceneInteriorTool::CreateControls()
{
    CreateDefaultControls(estDefault);
    pForm = new InteriorPanel(*this);
}

CCustomObject* ESceneInteriorTool::CreateObject(LPVOID data, LPCSTR name)
{
    auto* object = new InteriorBox(data, name);
    object->FParentTools = this;
    return object;
}

void ESceneInteriorTool::DrawInteriorPanel()
{
    if (ImGui::Checkbox("Outline only", &m_outlineOnly)) UI->RedrawScene();
    ImGui::TextUnformatted("Add places a box. Scale sets its dimensions.");
    for (auto* object : m_Objects)
    {
        ImGui::PushID(object);
        if (ImGui::Selectable(object->GetName(), object->Selected()))
        {
            SelectObjects(false);
            object->Select(true);
            UI->RedrawScene();
        }
        ImGui::PopID();
    }
}
