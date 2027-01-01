#pragma once

class ESceneShapeTool: public ESceneCustomOTool
{
	typedef ESceneCustomOTool inherited;
protected:
    // controls
    virtual void 		CreateControls			();
	virtual void 		RemoveControls			();
public:
						explicit ESceneShapeTool(ObjClassID id = OBJCLASS_SHAPE):ESceneCustomOTool(id) {}
	// definition
    IC LPCSTR			ClassName				(){return "shape";}
    IC LPCSTR			ClassDesc				(){return "Shape";}
    IC int				RenderPriority			(){return 20;}

    virtual void		Clear					(bool bSpecific=false){inherited::Clear(bSpecific);}
    // IO
    virtual bool   		IsNeedSave				(){return inherited::IsNeedSave();}
    virtual bool   		LoadStream            		(IReader&);
    virtual bool   		LoadLTX            		(CInifile&);
    virtual void   		SaveStream            		(IWriter&);
	virtual void   		SaveLTX            		(CInifile&, int id);
    virtual bool		LoadSelection      		(IReader&);
    virtual void		SaveSelection      		(IWriter&);

    virtual CCustomObject* CreateObject			(LPVOID data, LPCSTR name);
    		void		OnEditLevelBounds		(bool recalc);

    virtual void    	OnActivate  			();
    virtual void    	OnDeactivate			();
};

class ESceneInteriorTool final : public ESceneShapeTool
{
    bool m_outlineOnly = false;
protected:
    void CreateControls() override;
public:
    ESceneInteriorTool() : ESceneShapeTool(OBJCLASS_INTERIOR) {}
    LPCSTR ClassName() override { return "interior"; }
    LPCSTR ClassDesc() override { return "Interiors"; }
    // Do not invoke Shape's level-bound UI callbacks.
    void OnActivate() override { ESceneCustomOTool::OnActivate(); }
    void OnDeactivate() override { ESceneCustomOTool::OnDeactivate(); }
    CCustomObject* CreateObject(LPVOID data, LPCSTR name) override;
    void DrawInteriorPanel();
    bool OutlineOnly() const { return m_outlineOnly; }
};
