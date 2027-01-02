#include "stdafx.h"
#include "../../Layers/xrRender/dxRenderDeviceRender.h"
#include "../xrEUI/xrUITheme.h"
#include "../xrEUI/imgui_EditorEx.h"
UIMainMenuForm::UIMainMenuForm()
{
}

UIMainMenuForm::~UIMainMenuForm()
{
}

void UIMainMenuForm::Draw()
{
    if (IXBeginMainMenuBar())
    {
        if (ImGui::BeginMenu(SdkTr("File")))
        {
            if (ImGui::MenuItem(SdkTr("Save")))
            {
                ExecCommand(COMMAND_SAVE);
            }
            if (ImGui::MenuItem(SdkTr("Reload")))
            {
                ExecCommand(COMMAND_LOAD);
            }
            ImGui::Separator();
            if (ImGui::MenuItem(SdkTr("Save .xr")))
            {
                ExecCommand(COMMAND_SAVE_XR);
            }
            if (ImGui::MenuItem(SdkTr("Load .xr")))
            {
                ExecCommand(COMMAND_LOAD_XR);
            }
            ImGui::Separator();
            if (ImGui::MenuItem(SdkTr("Validate")))
            {
                ExecCommand(COMMAND_VALIDATE);
            }
            if (ImGui::MenuItem(SdkTr("Compact")))
            {
                ExecCommand(COMMAND_COMPACT_PARTICLES);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(SdkTr("Editors")))
        {
            if (ImGui::BeginMenu(SdkTr("Image")))
            {
                if (ImGui::MenuItem(SdkTr("Image Editor"), "")) { ExecCommand(COMMAND_IMAGE_EDITOR); }
                ImGui::Separator();
                if (ImGui::MenuItem(SdkTr("Synchronize Textures"), "")) { ExecCommand(COMMAND_REFRESH_TEXTURES); }
                if (ImGui::MenuItem(SdkTr("Cheack New Textures"), "")) { ExecCommand(COMMAND_CHECK_TEXTURES); }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu(SdkTr("Sounds")))
            {
                if (ImGui::MenuItem(SdkTr("Sound Editor"), "")) { ExecCommand(COMMAND_SOUND_EDITOR); }
                ImGui::Separator();
                if (ImGui::MenuItem(SdkTr("Synchronize Sounds (Soft)"), "")) { ExecCommand(COMMAND_SYNC_SOUNDS); }
                if (ImGui::MenuItem(SdkTr("Synchronize Sounds (Hard)"), "")) { ExecCommand(COMMAND_SYNC_SOUNDS_HARD); }
                ImGui::EndMenu();
            }
            if (ImGui::MenuItem(SdkTr("Light Anim Editor"), "")) { ExecCommand(COMMAND_LIGHTANIM_EDITOR); }
            if (ImGui::MenuItem(SdkTr("Minimap Editor"), "")) { ExecCommand(COMMAND_MINIMAP_EDITOR); }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(SdkTr("Options")))
        {
            DrawSdkOptions();
            if (ImGui::BeginMenu(SdkTr("Render")))
            {
                if (ImGui::BeginMenu(SdkTr("Quality")))
                {
                    static bool selected[4] = { false,false,true,false };
                    if (ImGui::MenuItem("25%", "", &selected[0]))
                    {
                        selected[1] = selected[2] = selected[3] = false;
                        UI->SetRenderQuality(1 / 4.f);
                        UI->RedrawScene();
                    }
                    if (ImGui::MenuItem("50%", "", &selected[1]))
                    {
                        selected[0] = selected[2] = selected[3] = false;
                        UI->SetRenderQuality(1 / 2.f);
                        UI->RedrawScene();
                    }
                    if (ImGui::MenuItem("100%", "", &selected[2]))
                    {
                        selected[1] = selected[0] = selected[3] = false;
                        UI->SetRenderQuality(1.f);
                        UI->RedrawScene();
                    }
                    if (ImGui::MenuItem("200%", "", &selected[3]))
                    {
                        selected[1] = selected[2] = selected[0] = false;
                        UI->SetRenderQuality(2.f);
                        UI->RedrawScene();
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu(SdkTr("Fill Mode")))
                {
                    bool selected[3] = { EDevice->dwFillMode == D3DFILL_POINT,EDevice->dwFillMode == D3DFILL_WIREFRAME,EDevice->dwFillMode == D3DFILL_SOLID };
                    if (ImGui::MenuItem(SdkTr("Point"), "", &selected[0]))
                    {
                        EDevice->dwFillMode = D3DFILL_POINT;
                        UI->RedrawScene();
                    }
                    if (ImGui::MenuItem(SdkTr("Wireframe"), "", &selected[1]))
                    {
                        EDevice->dwFillMode = D3DFILL_WIREFRAME;
                        UI->RedrawScene();
                    }
                    if (ImGui::MenuItem(SdkTr("Solid"), "", &selected[2]))
                    {
                        EDevice->dwFillMode = D3DFILL_SOLID;
                        UI->RedrawScene();
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu(SdkTr("Shader Mode")))
                {
                    bool selected[2] = { EDevice->dwShadeMode == D3DSHADE_FLAT,EDevice->dwShadeMode == D3DSHADE_GOURAUD };
                    if (ImGui::MenuItem(SdkTr("Flat"), "", &selected[0]))
                    {
                        EDevice->dwShadeMode = D3DSHADE_FLAT;
                        UI->RedrawScene();
                    }
                    if (ImGui::MenuItem(SdkTr("Gouraud"), "", &selected[1]))
                    {
                        EDevice->dwShadeMode = D3DSHADE_GOURAUD;
                        UI->RedrawScene();
                    }
                    ImGui::EndMenu();
                }
                {
                    bool selected = psDeviceFlags.test(rsEdgedFaces);
                    if (ImGui::MenuItem(SdkTr("Edged Faces"), "", &selected))
                    {
                        psDeviceFlags.set(rsEdgedFaces, selected);
                        UI->RedrawScene();
                    }
                }
                ImGui::Separator();
                {
                    bool selected = !Caps.bForceGPU_SW;
                    if (ImGui::MenuItem("RenderHW", "", &selected))
                    {
                        Caps.bForceGPU_SW = !selected;
                        UI->Resize();
                    }
                }
                ImGui::Separator();
                {
                    bool selected = psDeviceFlags.test(rsFilterLinear);
                    if (ImGui::MenuItem(SdkTr("Filter Linear"), "", &selected))
                    {
                        psDeviceFlags.set(rsFilterLinear, selected);
                        UI->RedrawScene();
                    }
                }
                {
                    bool selected = psDeviceFlags.test(rsRenderTextures);
                    if (ImGui::MenuItem(SdkTr("Textures"), "", &selected))
                    {
                        psDeviceFlags.set(rsRenderTextures, selected);
                        UI->RedrawScene();
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();
            {
                bool selected = psDeviceFlags.test(rsDrawSafeRect);
                if (ImGui::MenuItem(SdkTr("Draw Safe Rect"), "", &selected))
                {
                    psDeviceFlags.set(rsDrawSafeRect, selected);
                    UI->RedrawScene();
                }
            }
            {
                bool selected = psDeviceFlags.test(rsDrawGrid);
                if (ImGui::MenuItem(SdkTr("Draw Grid"), "", &selected))
                {
                    psDeviceFlags.set(rsDrawGrid, selected);
                    UI->RedrawScene();
                }
            }
            ImGui::Separator();
            {
                bool selected = psDeviceFlags.test(rsFog);
                if (ImGui::MenuItem(SdkTr("Fog"), "", &selected))
                {
                    psDeviceFlags.set(rsFog, selected);
                    UI->RedrawScene();
                }
            }
            ImGui::Separator();
            {
                bool selected = psDeviceFlags.test(rsMuteSounds);
                if (ImGui::MenuItem(SdkTr("Mute Sounds"), "", &selected))
                {
                    psDeviceFlags.set(rsMuteSounds, selected);
                }
            }
            {
                bool selected = psDeviceFlags.test(rsRenderRealTime);
                if (ImGui::MenuItem(SdkTr("Real Time"), "", &selected))
                {
                    psDeviceFlags.set(rsRenderRealTime, selected);
                }
            }
   
            ImGui::Separator();
            {
                bool selected = psDeviceFlags.test(rsStatistic);
                if (ImGui::MenuItem(SdkTr("Stats"), "", &selected)) { psDeviceFlags.set(rsStatistic, selected);  UI->RedrawScene(); }

            }
            ImGui::Separator();
            if (ImGui::MenuItem(SdkTr("Preferences"), "")) { ExecCommand(COMMAND_EDITOR_PREF); }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(SdkTr("Windows")))
        {
            {
                bool selected = AllowLogCommands();

                if (ImGui::MenuItem(SdkTr("Log"), "", &selected)) { ExecCommand(COMMAND_LOG_COMMANDS); }

                CUIThemeManager& ThemeInstance = CUIThemeManager::Get();
                bool selected2 = !ThemeInstance.IsClosed();
                if (ImGui::MenuItem(SdkTr("Theme"), "", &selected2))
                {
                    if (selected2)
                    {
                        if (!UI->HasWindow<CUIThemeManager>())
                        {
                            UI->Push(&ThemeInstance);
                        }
                        ThemeInstance.Show(true);
                    }
                    else
                        ThemeInstance.Show(false);
                }
            }
            ImGui::EndMenu();
        }
        IXEndMainMenuBar();
    }
}
