#include "stdafx.h"

#include "../xrCore/_std_extensions.h"
#include "imgui_impl_sdl3.h"
#include "IGame_Persistent.h"

#include <d3d11.h>
#include <string_view>
#include "VideoDemo.h"
#include "IGame_Level.h"
#include "Fmesh.h"
#include "Render.h"


#if defined(DEBUG) && !defined(_EDITOR)
VideoDemoOptions g_videoDemo;

static bool ogfViewerOpen = false;
static bool iconEditorOpen = false;

static void DrawIconEditor()
{
    if (!iconEditorOpen) return;
    static char section[128] = "";
    static xr_string active, atlas, mesh;
    static float angles[3] = {0.f, 0.f, 0.f};
    static int grid[4] = {0, 0, 1, 1};
    static float scale = 1.f, zoom = 1.f;
    ImGui::SetNextWindowSize(ImVec2(520.f, 460.f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Icon Editor", &iconEditorOpen))
    {
        ImGui::InputText("Item section", section, sizeof(section));
        ImGui::SameLine();
        if (ImGui::Button("Load section"))
        {
            active.clear();
            if (pSettings && pSettings->section_exist(section))
            {
                active = section;
                atlas = READ_IF_EXISTS(pSettings, r_string, section, "icons_texture", "ui\\ui_icon_equipment");
                mesh = READ_IF_EXISTS(pSettings, r_string, section, "ui3d_icon_visual",
                    READ_IF_EXISTS(pSettings, r_string, section, "visual", ""));
                const Fvector rotation = READ_IF_EXISTS(pSettings, r_fvector3, section, "ui3d_icon_rotation", Fvector().set(0.f, 0.f, 0.f));
                angles[0] = rotation.x; angles[1] = rotation.y; angles[2] = rotation.z;
                static const LPCSTR keys[] = {"inv_grid_x", "inv_grid_y", "inv_grid_width", "inv_grid_height"};
                for (int i = 0; i < 4; ++i) grid[i] = READ_IF_EXISTS(pSettings, r_s32, section, keys[i], i >= 2 ? 1 : 0);
                scale = READ_IF_EXISTS(pSettings, r_float, section, "inv_scale", 1.f);
                zoom = 1.f;
            }
        }
        if (active.empty()) ImGui::TextUnformatted("Enter an existing LTX item section.");
        else if (ImGui::BeginTabBar("Icon mode"))
        {
            if (ImGui::BeginTabItem("2D"))
            {
                ImGui::Text("Atlas: %s", atlas.c_str());
                ImGui::InputInt4("Grid X, Y, width, height", grid);
                ImGui::SliderFloat("Atlas scale", &scale, .1f, 4.f);
                u32 w = 0, h = 0;
                auto* handle = ::Render->IconAtlasForEditor(atlas.c_str(), w, h);
                const float pitch = 50.f * scale;
                const float x = grid[0] * pitch, y = grid[1] * pitch, iw = grid[2] * pitch, ih = grid[3] * pitch;
                if (handle && x >= 0.f && y >= 0.f && iw > 0.f && ih > 0.f && x + iw <= w && y + ih <= h)
                {
                    const float fit = _min(280.f / iw, 225.f / ih);
                    ImGui::Image((ImTextureID)(uintptr_t)handle, ImVec2(iw * fit, ih * fit),
                        ImVec2(x / w, y / h), ImVec2((x + iw) / w, (y + ih) / h));
                }
                else ImGui::TextUnformatted("Atlas missing or crop outside texture.");
                if (ImGui::Button("Copy 2D LTX values"))
                {
                    string256 values;
                    xr_sprintf(values, "inv_grid_x = %d\ninv_grid_y = %d\ninv_grid_width = %d\ninv_grid_height = %d\ninv_scale = %.3f",
                        grid[0], grid[1], grid[2], grid[3], scale);
                    ImGui::SetClipboardText(values);
                }
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("3D"))
            {
                ImGui::Text("Model: %s", mesh.c_str());
                ImGui::SliderFloat3("Yaw, pitch, roll", angles, -180.f, 180.f);
                ImGui::SliderFloat("Preview zoom", &zoom, .25f, 1.6f);
                if (ImGui::Button("Copy 3D LTX values"))
                {
                    string256 values;
                    xr_sprintf(values, "ui3d_icon_rotation = %.2f, %.2f, %.2f", angles[0], angles[1], angles[2]);
                    ImGui::SetClipboardText(values);
                }
                string_path file;
                if (g_pGamePersistent && !mesh.empty() && ::Render->SupportsItemPreview() &&
                    (FS.exist(file, "$game_meshes$", mesh.c_str()) || FS.exist(file, "$game_meshes$", mesh.c_str(), ".ogf")))
                {
                    if (auto* model = ::Render->model_Create(mesh.c_str()))
                    {
                        Fmatrix rotation;
                        rotation.setHPB(deg2rad(angles[0]), deg2rad(angles[1]), deg2rad(angles[2]));
                        if (::Render->RenderItemPreview(model, rotation, zoom, .5f))
                            if (const auto* texture = ::Render->ItemPreviewTextureForEditor())
                                ImGui::Image((ImTextureID)(uintptr_t)texture, ImVec2(420.f, 210.f));
                        ::Render->model_Delete(model);
                    }
                }
                else ImGui::TextUnformatted("Preview unavailable for this model or renderer.");
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
}

static void DrawOgfViewer()
{
    if (!ogfViewerOpen) return;
    static char path[256] = "";
    static xr_string selected;
    static const char* status = "Enter a path relative to gamedata/meshes";
    static float yaw = 155.f, pitch = -4.f, zoom = .85f;
    ImGui::SetNextWindowSize(ImVec2(560.f, 450.f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("OGF Viewer", &ogfViewerOpen))
    {
        ImGui::InputText("Mesh", path, sizeof(path));
        ImGui::SameLine();
        if (ImGui::Button("Load"))
        {
            selected.clear();
            string_path filename{};
            const std::string_view name(path);
            if (!name.empty() && name.front() != '/' && name.front() != '\\' &&
                name.find(':') == std::string_view::npos && name.find("..") == std::string_view::npos &&
                (FS.exist(filename, "$game_meshes$", path) || FS.exist(filename, "$game_meshes$", path, ".ogf")))
            {
                if (auto* reader = FS.r_open(filename))
                {
                    const auto bytes = reader->find_chunk(OGF_HEADER);
                    if (bytes >= sizeof(ogf_header))
                    {
                        ogf_header header{};
                        reader->r(&header, sizeof(header));
                        if (header.format_version == xrOGF_FormatVersion && header.type <= MT_TREE_PM)
                            selected = path;
                    }
                    FS.r_close(reader);
                }
            }
            status = selected.empty() ? "Mesh not found or unsupported OGF header" : "";
        }
        ImGui::SliderFloat("Yaw", &yaw, -180.f, 180.f);
        ImGui::SliderFloat("Pitch", &pitch, -80.f, 80.f);
        ImGui::SliderFloat("Zoom", &zoom, .25f, 1.8f);
        if (*status) ImGui::TextUnformatted(status);
        if (g_pGamePersistent && !selected.empty() && ::Render->SupportsItemPreview())
        {
            auto* model = ::Render->model_Create(selected.c_str());
            if (model)
            {
                Fmatrix rotation;
                rotation.setHPB(deg2rad(yaw), deg2rad(pitch), 0.f);
                const float width = _max(64.f, ImGui::GetContentRegionAvail().x);
                if (::Render->RenderItemPreview(model, rotation, zoom, .5f))
                    if (auto* texture = ::Render->ItemPreviewTextureForEditor())
                        ImGui::Image((ImTextureID)(uintptr_t)texture, ImVec2(width, width * .5f));
                ::Render->model_Delete(model);
            }
        }
    }
    ImGui::End();
}

static void DrawVideoDemoSettings()
{
    auto& demo = g_videoDemo;
    const bool active = demo.recording;
    ImGui::TextUnformatted(demo.paused ? "Paused" : demo.status);
    ImGui::Text("Captured: %u | Skipped: %u", demo.frames, demo.dropped);
    ImGui::TextUnformatted("Output: appdata/videodemo (MP4, video only)");
    ImGui::BeginDisabled(active);
    ImGui::SliderInt("FPS limit", &demo.fps, 15, 120);
    ImGui::SliderInt("Bitrate (Mbps)", &demo.bitrateMbps, 2, 40);
    ImGui::Checkbox("Allow hardware encoding", &demo.hardware);
    ImGui::Combo("Output size", &demo.scale, "Native\0Half resolution\0");
    ImGui::Checkbox("Include debug overlay", &demo.includeEditor);
    if (ImGui::Button("Low overhead: 30 FPS / half size")) { demo.fps = 30; demo.scale = 1; }
    ImGui::SameLine();
    if (ImGui::Button("Quality: 60 FPS / native")) { demo.fps = 60; demo.scale = 0; }
    ImGui::EndDisabled();
    constexpr auto keys = "F9\0F10\0F11\0F12\0Disabled\0";
    int* binds[] = {&demo.recordKey, &demo.pauseKey, &demo.stopKey};
    const char* labels[] = {"Record toggle", "Pause toggle", "Stop"};
    for (int i = 0; i < 3; ++i)
        if (ImGui::Combo(labels[i], binds[i], keys) && *binds[i] != 4)
            for (int j = 0; j < 3; ++j)
                if (i != j && *binds[i] == *binds[j]) *binds[j] = 4;
    if (active)
    {
        if (ImGui::Button(demo.paused ? "Resume" : "Pause")) demo.paused = !demo.paused;
        ImGui::SameLine();
        if (ImGui::Button("Stop and save")) demo.recording = demo.paused = false;
    }
    ImGui::TextUnformatted("Built-in Windows H.264 encoder. On D3D9 use half resolution / 30 FPS.");
}
#endif

static APILevel CurrentAPILevel = APILevel::DX11;

D3D_FEATURE_LEVEL FeatureLevel = D3D_FEATURE_LEVEL::D3D_FEATURE_LEVEL_11_0;
void* HWSwapchain = nullptr;

void* HWRenderDevice = nullptr;
void* HWRenderContext = nullptr;

void* RenderTexture = nullptr;
void* RenderSRV = nullptr;
void* RenderRTV = nullptr;

void* RenderDSV = nullptr;
void* SwapChainRTV = nullptr;

extern ENGINE_API BOOL g_appLoaded;
void DrawMainViewport()
{
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

	const ImGuiViewport* Viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowViewport(Viewport->ID);

	if (g_appLoaded)
	{
		ImGui::SetNextWindowBgAlpha(0.f);
	}

	ImGui::SetNextWindowPos(Viewport->Pos);
	ImGui::SetNextWindowSize(ImVec2((float)Device.TargetWidth, (float)Device.TargetHeight));
	if (ImGui::Begin("Main", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs)) {
		ImGui::SetCursorPos(ImVec2(0, 0));
		ImGui::GetWindowDrawList()->AddRect(Viewport->Pos, ImVec2((float)Device.TargetWidth + Viewport->Pos.x, (float)Device.TargetHeight + Viewport->Pos.y), 0xFFFFFFFF);
		ImGui::SetCursorPos(ImVec2(0, 0));
		ImGui::Image(RenderSRV, ImVec2((float)Device.TargetWidth, (float)Device.TargetHeight));
	}
	ImGui::End();

	ImGui::PopStyleVar();
	ImGui::PopStyleVar();
	ImGui::PopStyleVar();
}

void free_vid_mode_list()
{
	for (int i = 0; vid_mode_token[i].name; i++) {
		xr_free(vid_mode_token[i].name);
	}

	xr_free(vid_mode_token);
	vid_mode_token = nullptr;
}

struct _uniq_mode
{
	_uniq_mode(LPCSTR v) :_val(v) {}
	LPCSTR _val;
	bool operator() (LPCSTR _other) { return !_stricmp(_val, _other); }
};

bool sort_vid_mode(DXGI_MODE_DESC& left, DXGI_MODE_DESC& right) {
	auto leftString = xr_string::ToString(left.Width) + xr_string::ToString(left.Height);
	auto rightString = xr_string::ToString(right.Width) + xr_string::ToString(right.Height);

	if (leftString.length() == rightString.length()) {
		if (left.Width > right.Width) {
			return true;
		}
		else if (left.Width == right.Width) {
			return left.Height > right.Height;
		}

		return false;
	}

	return leftString.length() > rightString.length();
}

void fill_vid_mode_list()
{
	if (vid_mode_token != nullptr)		return;
	xr_vector<LPCSTR>	_tmp;
	xr_vector<DXGI_MODE_DESC>	modes;

	IDXGIOutput* pOutput = nullptr;
	IDXGIAdapter* pAdapter = nullptr;
	IDXGIFactory* pFactory = nullptr;
	R_CHK(CreateDXGIFactory(IID_PPV_ARGS(&pFactory)));
	pFactory->EnumAdapters(0, &pAdapter);
	pAdapter->EnumOutputs(0, &pOutput);
	pAdapter->Release();
	pFactory->Release();
	VERIFY(pOutput);

	UINT num = 0;
	DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
	UINT flags = 0;

	// Get the number of display modes available
	pOutput->GetDisplayModeList(format, flags, &num, 0);

	// Get the list of display modes
	modes.resize(num);
	pOutput->GetDisplayModeList(format, flags, &num, &modes.front());

	_RELEASE(pOutput);

	std::sort(modes.begin(), modes.end(), sort_vid_mode);

	for (u32 i = 0; i < num; ++i)
	{
		DXGI_MODE_DESC& desc = modes[i];
		string32 str;

		if (desc.Width < 1024)
			continue;

		xr_sprintf(str, sizeof(str), "%dx%d", desc.Width, desc.Height);

		if (_tmp.end() != std::find_if(_tmp.begin(), _tmp.end(), _uniq_mode(str)))
			continue;

		_tmp.push_back(nullptr);
		_tmp.back() = xr_strdup(str);
	}

	u32 _cnt = (u32)_tmp.size() + 1;

	vid_mode_token = xr_alloc<xr_token>(_cnt);

	vid_mode_token[_cnt - 1].id = -1;
	vid_mode_token[_cnt - 1].name = nullptr;

#ifdef DEBUG
	Msg("Available video modes[%d]:", _tmp.size());
#endif // DEBUG
	for (u32 i = 0; i < _tmp.size(); ++i)
	{
		vid_mode_token[i].id = i;
		vid_mode_token[i].name = _tmp[i];
#ifdef DEBUG
		Msg("[%s]", _tmp[i]);
#endif // DEBUG
	}
}

bool CreateD3D9();
bool UpdateBuffersD3D9();
void ResizeBuffersD3D9(u16 Width, u16 Height);
void DestroyD3D9();

bool CreateD3D11();
bool UpdateBuffersD3D11();
void ResizeBuffersD3D11(u16 Width, u16 Height);
void DestroyD3D11();

bool CRenderDevice::InitRenderDeviceEditor()
{
	fill_vid_mode_list();

	if (!CreateD3D9())
	{
		return false;
	}

	Device.TargetWidth = psCurrentVidMode[0];
	Device.TargetHeight = psCurrentVidMode[1];
	CurrentAPILevel = APILevel::DX9;

	return true;
}

bool CRenderDevice::InitRenderDevice(APILevel API)
{
	PROF_EVENT("InitRenderDevice");
	fill_vid_mode_list();

	CImGuiManager& ImManager = CImGuiManager::Instance();

	ImManager.PlatformNewFrameCallback = ImGui_ImplSDL3_NewFrame;
	ImManager.PlatformDestroyCallback = ImGui_ImplSDL3_Shutdown;
	ImManager.PlatformInitCallback = []() { ImGui_ImplSDL3_InitForD3D(g_AppInfo.Window); };

	ImManager.InitPlatform();

	ImManager.ApplyMainViewport(DrawMainViewport);
	ImManager.Subscribe("Dockspace", CImGuiManager::ERenderPriority::eHight, []()
	{
		auto& States = Engine.External.EditorStates;

		if (ImGui::BeginMainMenuBar()) 
		{
			if (ImGui::BeginMenu("File"))
			 {
				if (ImGui::MenuItem("Exit", "")) 
				{
					g_pEventManager->Event.Defer("KERNEL:disconnect");
					g_pEventManager->Event.Defer("KERNEL:quit");
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("View")) {
				ImGui::MenuItem("Actor InfoPortions", nullptr, &States[static_cast<u8>(EditorUI::ActorInfos)]);
				ImGui::MenuItem("Scenes Viewer", nullptr, &States[static_cast<u8>(EditorUI::ScenesViewer)]);

				// TODO: Необходима доработка, лог выводится некорректно
				//ImGui::MenuItem("Console", nullptr, &States[static_cast<u8>(EditorUI::CmdConsole)]);
				
				ImGui::MenuItem("Console variables", nullptr, &States[static_cast<u8>(EditorUI::CmdVars)]);
				
				// TODO: Необходима доработка
				// ImGui::MenuItem("Effectors", nullptr, &States[static_cast<u8>(EditorUI::CameraEffectors)]);

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Game"))
			{
				#if defined(DEBUG) && !defined(_EDITOR)
                if (ImGui::MenuItem("OGF Viewer", nullptr, &ogfViewerOpen) && ogfViewerOpen) iconEditorOpen = false;
                if (ImGui::MenuItem("Icon Editor", nullptr, &iconEditorOpen) && iconEditorOpen) ogfViewerOpen = false;
                if (ImGui::MenuItem("Demo Editor", nullptr, false, g_videoDemo.supported && g_pGameLevel && !g_videoDemo.recording))
                    g_videoDemo.recording = true;
                if (ImGui::BeginMenu("Video recording settings"))
                {
                    DrawVideoDemoSettings();
                    ImGui::EndMenu();
                }
                #endif
				ImGui::MenuItem("Spawn Manager", nullptr, &States[static_cast<u8>(EditorUI::Game_SpawnManager)]);
				ImGui::MenuItem("Weapon Manager", nullptr, &States[static_cast<u8>(EditorUI::Game_WeaponManager)]);
				ImGui::MenuItem("Search Manager", nullptr, &States[static_cast<u8>(EditorUI::Game_SearchManager)]);
				ImGui::MenuItem("Weather Editor", nullptr, &States[static_cast<u8>(EditorUI::Weather)]);
				//ImGui::MenuItem("Time Manager", nullptr, &States[static_cast<u8>(EditorUI::Game_TimeManager)]);
					ImGui::MenuItem("Hud Adjust", nullptr, &States[static_cast<u8>(EditorUI::Game_HudAdjustManager)]);
				ImGui::MenuItem("Hud Adjust (Legacy)", nullptr, &States[static_cast<u8>(EditorUI::HudAdjust)]);

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Debug"))
			{
				ImGui::MenuItem("Shader Debug", nullptr, &States[static_cast<u8>(EditorUI::Shaders)]);
				ImGui::MenuItem("Render Debug", nullptr, &States[static_cast<u8>(EditorUI::DebugDraw)]);
			#if defined(IXRAY_PROFILER)
				if (ImGui::MenuItem("Optick Start Capture"))
				{
					PROF_START_CAPTURE();
				}

				if (ImGui::MenuItem("Optick Stop Capture"))
				{
					PROF_STOP_CAPTURE();

					string256 currentDate{};
					string256 currentTime{};

					Time time{};
					xr_strconcat(currentDate, time.GetYearString().c_str(), ".", time.GetMonthString().c_str(), ".", time.GetDayString().c_str());
					xr_strconcat(currentTime, time.GetHoursString().c_str(), ".", time.GetMinutesString().c_str(), ".", time.GetSecondsString().c_str());
					string_path optickFileName{};
					xr_strconcat(optickFileName, "ixray-optick-", currentDate, "-", currentTime, "-", Core.UserName, ".opt");

					PROF_SAVE_CAPTURE(optickFileName);
				}
			#endif
				
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Tools"))
			{
				ImGui::MenuItem("Lua: Run code", nullptr, &States[static_cast<u8>(EditorUI::LuaCodespace)]);
				ImGui::MenuItem("Lua: Attach to VSCode", nullptr, &States[static_cast<u8>(EditorUI::LuaDebug)]);

				if (ImGui::BeginMenu("Editors##ToolsInGameImGui"))
				{
					ImGui::MenuItem("OMF##ToolsInGameImGui", nullptr, &States[static_cast<u8>(EditorUI::Tools_OMFEditor)]);
					ImGui::EndMenu();
				}


				ImGui::EndMenu();
			}

			ImGui::MenuItem("Click `Alt`");
			ImGui::EndMainMenuBar();
		}

#if defined(DEBUG) && !defined(_EDITOR)
        DrawOgfViewer();
        DrawIconEditor();
#endif
		const ImGuiViewport* Viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(Viewport->WorkPos);
		ImGui::SetNextWindowSize(Viewport->WorkSize);
		ImGui::SetNextWindowViewport(Viewport->ID);
		ImGui::SetNextWindowBgAlpha(0);

		constexpr ImGuiWindowFlags dockspace_window_flags = 0
			| ImGuiWindowFlags_NoTitleBar
			| ImGuiWindowFlags_NoCollapse
			| ImGuiWindowFlags_NoResize
			| ImGuiWindowFlags_NoMove
			| ImGuiWindowFlags_NoDocking
			| ImGuiWindowFlags_NoNavFocus;
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		if (ImGui::Begin("DockSpaceViewport_Main", nullptr, dockspace_window_flags)) 
		{
			ImGui::DockSpace(ImGui::GetID("DockSpace"), ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_PassthruCentralNode);
		}
		ImGui::End();
		ImGui::PopStyleVar();
		ImGui::PopStyleVar();
		ImGui::PopStyleVar();
	});

	switch (API) {

	case APILevel::DX9:
		if (!CreateD3D9()) {
			return false;
		}
		break;

#ifndef _EDITOR
	case APILevel::DX11:
		if (!CreateD3D11()) {
			return false;
		}
		break;

#endif
	default:
		break;
	}

	if (HWRenderDevice == nullptr) {
		return false;
	}

	Device.TargetWidth = psCurrentVidMode[0];
	Device.TargetHeight = psCurrentVidMode[1];
	CurrentAPILevel = API;
	return true;
}

void CRenderDevice::DestroyRenderDevice()
{
	CImGuiManager::Instance().Destroy();

	switch (CurrentAPILevel) 
	{
	case APILevel::DX9:  DestroyD3D9(); break;
	case APILevel::DX11: DestroyD3D11(); break;
	default: break;
	}

	free_vid_mode_list();
}

void* CRenderDevice::GetRenderDevice()
{
	return HWRenderDevice;
}

void* CRenderDevice::GetRenderContext()
{
	return HWRenderContext;
}

void* CRenderDevice::GetRenderTexture()
{
	// FX: Use ImGui render for Debug Draw mode
#ifdef DEBUG_DRAW
	return RenderRTV;
#else
	return SwapChainRTV;
#endif
}

void* CRenderDevice::GetDepthTexture()
{
	return RenderDSV;
}

void* CRenderDevice::GetSwapchainTexture()
{
	return SwapChainRTV;
}

void* CRenderDevice::GetSwapchain()
{
	return HWSwapchain;
}

u32	CRenderDevice::GetSwapchainWidth()
{
	return TargetWidth;
}

u32	CRenderDevice::GetSwapchainHeight()
{
	return TargetHeight;
}

u32 CRenderDevice::GetTimeDeltaSafe(u32 starttime)
{
	u32 curtime = dwTimeGlobal;
	u32 result = curtime - starttime;

	if (result > curtime)
		result = u32(-1) - starttime + curtime;

	return result;
}

u32 CRenderDevice::GetTimeDeltaSafe(u32 starttime, u32 endtime)
{
	u32 result = endtime - starttime;

	if (result > endtime)
		result = u32(-1) - starttime + endtime;

	return result;
}

void CRenderDevice::ResizeBuffers(u32 Width, u32 Height)
{
	switch (CurrentAPILevel)
	{
	case APILevel::DX9:  ResizeBuffersD3D9(Width, Height); break;
	case APILevel::DX11: ResizeBuffersD3D11(Width, Height); break;
	default: break;
	}

	Device.TargetWidth = Width;
	Device.TargetHeight = Height;
}

void CRenderDevice::ResizeWindow(u32 width, u32 height)
{
	if (psDeviceFlags.is(rsFullscreen)) 
	{
        SDL_DisplayMode displayMode{};
        const auto display = SDL_GetDisplayForWindow(g_AppInfo.Window);
        const bool found = SDL_GetClosestFullscreenDisplayMode(display, width, height, 0.f, false, &displayMode);
        if (!SDL_SetWindowFullscreenMode(g_AppInfo.Window, found ? &displayMode : nullptr) ||
            !SDL_SetWindowFullscreen(g_AppInfo.Window, true))
            Msg("! Fullscreen mode change failed: %s", SDL_GetError());
	}
	else 
	{
		SDL_SetWindowFullscreen(g_AppInfo.Window, 0);
		SDL_SetWindowSize(g_AppInfo.Window, width, height);

		const bool bCentered = !Core.ParamsData.test(ECoreParams::no_center_screen);
		if (bCentered) {
			SDL_SetWindowPosition(g_AppInfo.Window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
		}
	}

	ResizeBuffers(width, height);
}

D3D_FEATURE_LEVEL CRenderDevice::GetFeatureLevel()
{
	return FeatureLevel;
}

RENDERDOC_API_1_6_0* CRenderDevice::GetRenderDocAPI()
{
	return pRDocAPI;
}

void CRenderDevice::BeginRender()
{
	PROF_EVENT("CRenderDevice::BeginRender");

	CImGuiManager::Instance().NewPlatformFrame();
	CImGuiManager::Instance().UpdateCapture();
}

void CRenderDevice::EndRender()
{
}