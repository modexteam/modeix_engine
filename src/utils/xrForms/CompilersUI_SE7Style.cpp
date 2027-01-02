#include <imgui.h>

#include "../../xrCore/xrCore.h"
#include "../../xrCore/SdkUiLanguage.h"
#include "CompilersUI.h"
#include "cl_log.h"
#include <timeapi.h>
#include <algorithm>

//Ex: 25, 200, 50, 255 -> 0.0980392, 0.784314, 0.196078, 1
#define RGBAColor(r,g,b,a) r/(float)255, g/(float)255, b/(float)255, a/(float)255
extern size_t GetHeapMemory();

bool ShowMainUI = true;

extern CompilersMode gCompilerMode;

void InitializeUIData()
{
	string_path LevelsDir = {};
	FS.update_path(LevelsDir, "$game_levels$", "");

    std::error_code error;
    const std::filesystem::directory_iterator end;
    for (std::filesystem::directory_iterator it(LevelsDir, error); !error && it != end; it.increment(error))
	{
        const xr_path Dir = it->path();
        std::error_code entryError;
        if (!it->is_directory(entryError))
			continue;

		auto& LevelInfo = gCompilerMode.Files.emplace_back();
		LevelInfo.Name = Dir.xfilename();
	}
    if (error) Msg("! Cannot enumerate compiler location folders in %s: %s", LevelsDir, error.message().c_str());
    std::sort(gCompilerMode.Files.begin(), gCompilerMode.Files.end(),
        [](const LevelFileData& a, const LevelFileData& b) { return a.Name < b.Name; });
}

static bool autoScroll = true;
static bool hideLogSection = true;
static bool ResizeMaximal = false;


void DrawCompilerConfig();
void DrawAIConfig();
void DrawDOConfig();
void DrawLCConfig();


static const char* Tr(const char* english, const char* russian)
{
    return gCompilerAppearance.language == 1 && gCompilerAppearance.cyrillicFont ? russian : english;
}

static void DrawOptions()
{
    // Stable IDs keep the popup and selected tab open across language changes.
    if (ImGui::Button(Tr("Options###compiler_options", "Настройки###compiler_options")))
        ImGui::OpenPopup("CompilerOptionsPopup");
    if (!ImGui::BeginPopup("CompilerOptionsPopup")) return;

    if (ImGui::BeginTabBar("CompilerOptionsTabs"))
    {
        if (ImGui::BeginTabItem(Tr("Language###language", "Язык###language")))
        {
            bool changed = ImGui::RadioButton("English", &gCompilerAppearance.language, 0);
            ImGui::BeginDisabled(!gCompilerAppearance.cyrillicFont);
            changed |= ImGui::RadioButton("Русский", &gCompilerAppearance.language, 1);
            ImGui::EndDisabled();
            if (changed) ModeIX::WriteSdkLanguage(gCompilerAppearance.language);
            if (!gCompilerAppearance.cyrillicFont)
                ImGui::TextUnformatted("Russian requires the Windows Segoe UI font.");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(Tr("Theme###theme", "Тема###theme")))
        {
            const char* themes[] = {"Mode-IX", Tr("Dark", "Тёмная"), Tr("Light", "Светлая"), Tr("Classic", "Классическая")};
            bool changed = ImGui::Combo(Tr("Preset###preset", "Профиль###preset"), &gCompilerAppearance.theme, themes, IM_ARRAYSIZE(themes));
            changed |= ImGui::Checkbox(Tr("Custom accent", "Свой акцент"), &gCompilerAppearance.customAccent);
            ImGui::BeginDisabled(!gCompilerAppearance.customAccent);
            changed |= ImGui::ColorEdit3(Tr("Accent color", "Цвет акцента"), gCompilerAppearance.accent, ImGuiColorEditFlags_NoInputs);
            ImGui::EndDisabled();
            changed |= ImGui::SliderFloat(Tr("Corner rounding", "Скругление"), &gCompilerAppearance.rounding, 0.f, 12.f, "%.0f");
            if (ImGui::Button(Tr("Reset appearance", "Сбросить оформление")))
            {
                const auto language = gCompilerAppearance.language;
                const auto font = gCompilerAppearance.cyrillicFont;
                gCompilerAppearance = {};
                gCompilerAppearance.language = language;
                gCompilerAppearance.cyrillicFont = font;
                changed = true;
            }
            if (changed) ApplyCompilerAppearance();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::EndPopup();
}

void RenderMainUI()
{
	int Size[2] = {};
 	SDL_GetWindowSize(g_AppInfo.Window, &Size[0], &Size[1]);


	ImGui::SetNextWindowPos({ 0, 0 });
	ImGui::SetNextWindowSize({ (float)Size[0], (float)Size[1] });
	

	if (!ShowMainUI) 
	{
		RenderCompilerUI(Size[0], Size[1]);
		return;
	}

	if ( Size[0] != 1000 || Size[1] != 650)
	{
		SDL_SetWindowSize(g_AppInfo.Window, 1000, 650);
	}

	if (ImGui::Begin("MainForm", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNavFocus))
	{
        DrawOptions();
		ImVec2 ListBoxSize = { float(Size[0] - 20), float ( Size[1] - 145) };
		if (ImGui::BeginTable("##Levels", 5, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY, ListBoxSize))
		{
			// 
			ImGui::TableSetupColumn(Tr("Levels", "Локации"));
			ImGui::TableSetupColumn(Tr("Settings", "Параметры"));
			ImGui::TableSetupColumn("xrLC");
			ImGui::TableSetupColumn("xrAI");
			ImGui::TableSetupColumn("xrDO");

			ImGui::TableHeadersRow();

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			
            if (ImGui::SmallButton(Tr("Select all", "Выбрать все")))
                for (auto& file : gCompilerMode.Files) file.Select = true;
            ImGui::SameLine();
            if (ImGui::SmallButton(Tr("Clear", "Снять выбор")))
                for (auto& file : gCompilerMode.Files) file.Select = false;
            if (gCompilerMode.Files.empty()) ImGui::TextUnformatted(Tr("No exported locations", "Нет экспортированных карт"));
			ImVec2 ListBoxSize2 = { 200, float(Size[1] - 210) };
			if (  ImGui::BeginTable("##Levels", 2, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY, ListBoxSize2)  )
			{
				ImGui::TableSetupColumn(Tr("Name", "Название"));
				ImGui::TableSetupColumn(Tr("Prop", "Выбор"));
				ImGui::TableHeadersRow();

				for (auto& [File, Selected] : gCompilerMode.Files)
				{
					ImGui::TableNextRow();
					ImGui::TableNextColumn();
					xr_string U8Str = Platform::ANSI_TO_UTF8(File);
					if (ImGui::Selectable(U8Str.c_str(), Selected)) Selected = !Selected;

					ImGui::TableNextColumn();
					ImGui::Checkbox(("##check" + File).c_str(), &Selected);
				}
				ImGui::EndTable();
			}

			ImGui::TableNextColumn();
			
			DrawCompilerConfig();
			
			ImGui::TableNextColumn();
			
			DrawLCConfig();

			ImGui::TableNextColumn();

			DrawAIConfig();

			ImGui::TableNextColumn();

			DrawDOConfig();

			ImGui::EndTable();  
		}
	}
	 
    static xr_string inputError;
    const bool compileAI = gCompilerMode.AI && gCompilerMode.AI_BuildLevel;
    const bool buildSpawn = gCompilerMode.AI && gCompilerMode.AI_BuildSpawn;
    const bool hasSelection = std::any_of(gCompilerMode.Files.begin(), gCompilerMode.Files.end(),
        [](const LevelFileData& file) { return file.Select; });
    ImGui::BeginDisabled(!hasSelection || !(gCompilerMode.LC || compileAI || buildSpawn || gCompilerMode.DO));
    const bool run = ImGui::Button(Tr("Run Compiler", "Запустить сборку"), {ImGui::GetContentRegionAvail().x, 32});
    ImGui::EndDisabled();
    if (run)
    {
        inputError.clear();
        const xr_string output = gCompilerMode.AI_spawn_name;
        size_t spawnListLength = 0;
        if (buildSpawn && (output.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != xr_string::npos))
            inputError = Tr("Use a spawn name without extension: letters, digits, underscore or dash.", "Укажите имя без расширения: латиница, цифры, подчёркивание или дефис.");
        xr_vector<xr_string> spawnLocations;
        if (buildSpawn && inputError.empty())
        {
            string_path configPath;
            FS.update_path(configPath, "$game_config$", "game.ltx");
            if (!FS.exist(configPath)) inputError = Tr("Missing configs/game.ltx.", "Не найден configs/game.ltx.");
            else
            {
                CInifile config(configPath);
                if (!config.section_exist("levels")) inputError = Tr("Missing [levels] in game.ltx.", "Нет секции [levels] в game.ltx.");
                else
                {
                    LPCSTR section, value;
                    for (u32 i = 0; config.r_line("levels", i, &section, &value); ++i)
                        if (config.section_exist(section) && config.line_exist(section, "name") &&
                            config.line_exist(section, "id") && config.line_exist(section, "offset"))
                            spawnLocations.emplace_back(config.r_string(section, "name"));
                }
            }
            if (gCompilerMode.AI_StartActor[0] && !std::any_of(gCompilerMode.Files.begin(), gCompilerMode.Files.end(),
                [](const LevelFileData& file) { return file.Select &&
                    _stricmp(file.Name.c_str(), gCompilerMode.AI_StartActor) == 0; }))
                inputError = Tr("The actor start location must be selected.", "Отметьте стартовую локацию актёра.");
        }
        for (const auto& file : gCompilerMode.Files)
        {
            if (!file.Select || !inputError.empty()) continue;
            const auto require = [&](const char* filename) {
                const xr_string relative = file.Name + "\\" + filename;
                if (!FS.exist("$game_levels$", relative.c_str()) && inputError.empty())
                    inputError = xr_string(Tr("Missing ", "Не найден ")) + relative +
                        Tr(". Export or compile the level first.", ". Сначала экспортируйте или соберите локацию.");
            };
            if (gCompilerMode.LC || compileAI || gCompilerMode.DO) require("build.prj");
            if (compileAI) require("build.aimap");
            if (gCompilerMode.DO) require("build.details");
            if (buildSpawn)
            {
                if (!std::any_of(spawnLocations.begin(), spawnLocations.end(), [&](const xr_string& name) {
                    return _stricmp(file.Name.c_str(), name.c_str()) == 0;
                })) inputError = file.Name + Tr(" is not registered in game.ltx [levels].", " не зарегистрирована в секции [levels] файла game.ltx.");
                spawnListLength += file.Name.size() + 1;
                if (spawnListLength >= sizeof(string4096) || file.Name.find(',') != xr_string::npos)
                    inputError = Tr("The selected spawn level list is too long or contains a comma in a level name.", "Список слишком длинный или имя локации содержит запятую.");
                require("level.spawn");
                require("level.game");
                if (!compileAI) require("level.ai");
            }
        }
        if (inputError.empty())
        {
            GetIterationData().clear();
            for (const auto& file : gCompilerMode.Files)
                if (file.Select) Msg("Level for building: %s", file.Name.c_str());
            ShowMainUI = false;
            extern void StartCompile();
            StartCompile();
        }
    }
    if (!inputError.empty()) ImGui::TextWrapped("%s", inputError.c_str());

	if (true)
	{
		ImGui::Separator();

		if (ImGui::Button(autoScroll ? Tr("Disable Auto-Scroll", "Отключить автопрокрутку") : Tr("Enable Auto-Scroll", "Включить автопрокрутку")))
		{
			autoScroll = !autoScroll;
		}

		ImGui::SameLine();

		if (ImGui::Button(!ResizeMaximal ? Tr("Maximal resize", "Развернуть") : Tr("Minimal resize", "Свернуть")))
		{
			ResizeMaximal = !ResizeMaximal;
		}

		ImGui::SameLine();
		 
		ImGui::TextColored(ImVec4{ 0, 0.9, 0, 1 }, "Memory: %u mb", GetHeapMemory() / 1024 / 1024);

		ImGui::SameLine();

		ImGui::Checkbox("ShowMain", &ShowMainUI);
	}
 
	ImGui::End();


	/*
		Якорный переход просчитывается по порядку.
			Первый yButton будет связан с первым yRow

		yButton - может иметь любое название.
	*/

	// для включения
	//    \/
	if (false && ImGui::Begin("DemoWindow##dw02", 0, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse))
	{
///////////////////////////////////////////////
#define yButton(text) ++yStep; if (ImGui::Button(text)) colClick = yStep;
#define yRow()   ++yStep; ImGui::TableNextRow(); ImGui::TableNextColumn(); if (yStep == colClick) { ImGui::SetScrollHereY(0.0f); colClick = 0; }
///////////////////////////////////////////////

		ImVec2 winSize = ImGui::GetWindowSize();
		//
		int yStep = 0;
		int colClick = 0;

		ImGui::BeginGroup();
			yButton(Tr("Compiler", "Компилятор"));
			yButton("xrLC");
			yButton("xrAI");
			yButton("xrDO");
		ImGui::EndGroup();

		ImGui::SameLine();
		
		yStep = 0;
		ImVec2 ListBoxSize = { -1, -1 };
		if (ImGui::BeginTable("##DemoContent", 1, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Borders| ImGuiTableFlags_ScrollY, ListBoxSize))
		{
			ImGui::TableSetupColumn("c1");
			
			yRow();

			ImGui::Text(Tr("Compiler", "Компилятор"));
			ImGui::Separator();
			DrawCompilerConfig();

			yRow();

			ImGui::Text("xrLC");
			ImGui::Separator();
			DrawLCConfig();

			yRow();

			ImGui::Text("xrAI");
			ImGui::Separator();
			DrawAIConfig();

			yRow();

			ImGui::Text("xrDO");
			ImGui::Separator();
			DrawDOConfig();

			//Заглушка
			ImGui::Dummy({ 0,winSize.y -123});

			ImGui::EndTable();
		}
		ImGui::End();
	}
}

int item_current_selected = 2;
int item_current_jitter = 2;
int item_current_jitter_mu = 6;

const char* items[] = { "1024", "2048", "4096", "8192" };
const char* itemsJitter[] = { "1", "4", "9" };
const char* itemsJitterMU[] = { "0", "1", "2", "3", "4", "5", "6"};

void DrawLCConfig()
{
	//if (ImGui::BeginChild("LC", { 200, 415 }, ImGuiChildFlags_Border, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings))
	{
		ImGui::PushID("xrLC");
		ImGui::Checkbox(Tr("Geometry & light", "Геометрия и свет"), &gCompilerMode.LC);
		ImGui::Separator();

		ImGui::BeginDisabled(!gCompilerMode.LC);

		// ImGui::Checkbox("GI (Radiosity)", &gCompilerMode.LC_GI);
		ImGui::Checkbox(Tr("No Sun", "Без солнца"), &gCompilerMode.LC_NoSun);
		ImGui::Checkbox(Tr("No Smooth Group", "Без групп сглаживания"), &gCompilerMode.LC_NoSMG);
		ImGui::Checkbox(Tr("Noise", "Шум"), &gCompilerMode.LC_Noise);
		ImGui::Checkbox(Tr("Tesselation", "Тесселяция"), &gCompilerMode.LC_Tess);
		ImGui::Checkbox(Tr("Skip invalid faces", "Пропуск неверных граней"), &gCompilerMode.LC_SkipInvalidFaces);
		ImGui::Checkbox(Tr("Texture RGBA", "Текстуры RGBA"), &gCompilerMode.LC_tex_rgba);
		ImGui::Checkbox(Tr("Skip Subdivide", "Без разбиения"), &gCompilerMode.LC_NoSubdivide);
		ImGui::Checkbox(Tr("Skip Welding", "Без сварки"), &gCompilerMode.LC_skipWeld);
 
		ImGui::Separator();

		ImGui::SetNextItemWidth(100);
		if (ImGui::Combo("lmaps", &item_current_selected, items, 4))
 			gCompilerMode.LC_sizeLmaps = atoi(items[item_current_selected]);
		ImGui::Checkbox("LMAP places by se7kills", &gCompilerMode.LC_LmapsAlternative);
 
		ImGui::Separator();
		ImGui::Checkbox(Tr("Overload Prebuild", "Сменить параметры"), &gCompilerMode.IsOverloadedSettings);

		ImGui::BeginDisabled(!gCompilerMode.IsOverloadedSettings);
		
			ImGui::SetNextItemWidth(100);
			ImGui::Combo("JitterMU", &item_current_jitter_mu, itemsJitterMU, 7);
			ImGui::SetNextItemWidth(100);
			ImGui::Combo("Jitter", &item_current_jitter, itemsJitter, 3);
 			ImGui::SetNextItemWidth(100);
			ImGui::InputFloat(Tr("Pixels", "Пиксели"), &gCompilerMode.LC_Pixels);
 			ImGui::SetNextItemWidth(100);
			ImGui::InputFloat(Tr("Dist Weld", "Порог сварки"), &gCompilerMode.WeldDistance);

			gCompilerMode.LC_JSample   = atoi(itemsJitter[item_current_jitter]);
			gCompilerMode.LC_JSampleMU = atoi(itemsJitterMU[item_current_jitter_mu]);
	 
			ImGui::EndDisabled();
		ImGui::EndDisabled();
		
		ImGui::PopID();
		//ImGui::EndChild();
	}


}

void DrawDOConfig()
{
	ImGui::PushID("xrDO");
	ImGui::Checkbox(Tr("Grass / details (xrDO)", "Трава и детали (xrDO)"), &gCompilerMode.DO);
	ImGui::Separator();

	ImGui::TextWrapped(Tr("Uses exported build.details.", "Требуется build.details."));

	ImGui::PopID();
}

void DrawAIConfig()
{
	//if (ImGui::BeginChild("AI", { 200, 370 }, ImGuiChildFlags_Border, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings))
	{
			ImGui::Checkbox(Tr("AI Compiler", "Компилятор ИИ"), &gCompilerMode.AI);
		
			ImGui::BeginDisabled(!gCompilerMode.AI);

			ImGui::Separator();

			ImGui::Checkbox(Tr("Build AI map", "Собрать AI-сетку"), &gCompilerMode.AI_BuildLevel);
		 
				ImGui::BeginDisabled(!gCompilerMode.AI_BuildLevel);

				ImGui::Checkbox(Tr("Draft AI-Map", "Черновая сетка"), &gCompilerMode.AI_Draft);
				ImGui::Checkbox(Tr("Pure Covers", "Чистые укрытия"), &gCompilerMode.AI_PureCovers);
				ImGui::Checkbox(Tr("Verify", "Проверка"), &gCompilerMode.AI_Verify);
				ImGui::Checkbox(Tr("Verbose", "Подробный журнал"), &gCompilerMode.AI_Verbose);
	  
				ImGui::EndDisabled();
		
			ImGui::Separator();

			ImGui::Checkbox(Tr("Build selected spawn", "Собрать выбранный спавн"), &gCompilerMode.AI_BuildSpawn);
				ImGui::BeginDisabled(!gCompilerMode.AI_BuildSpawn);
				
				ImGui::Checkbox(Tr("No Separator Check", "Без проверки разделителей"), &gCompilerMode.AI_NoSeparatorCheck);

				ImGui::Text(Tr("Output name (no .spawn):", "Имя файла без .spawn:"));
				ImGui::InputText("#1", gCompilerMode.AI_spawn_name, sizeof(gCompilerMode.AI_spawn_name));
				ImGui::Text(Tr("Name level start:", "Стартовая локация:"));
				ImGui::InputText("#2", gCompilerMode.AI_StartActor, sizeof(gCompilerMode.AI_StartActor));
 
				ImGui::EndDisabled();

			ImGui::EndDisabled();
			//ImGui::EndChild();
	}
}

extern bool SaveCForm;

void DrawCompilerConfig()
{
	//if (ImGui::BeginChild(Tr("Settings", "Параметры"), { 170, 370 }, ImGuiChildFlags_Border, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings))
	{
		ImGui::Checkbox(Tr("Silent mode", "Тихий режим"), &gCompilerMode.Silent);
		ImGui::Checkbox(Tr("Use Intel Embree", "Использовать Embree"), &gCompilerMode.Embree);
		ImGui::Separator();

		ImGui::TextColored(ImVec4(RGBAColor(204, 102, 102, 255)), "(Warning Disable MU in raycast)");

		ImGui::Checkbox(Tr("Embree Optimized", "Оптимизация Embree"), &gCompilerMode.Embree_SplitBVH);

		ImGui::TextColored(ImVec4(RGBAColor(0, 255, 0, 255)), "(This Only For Build BVH)");
		ImGui::Checkbox(Tr("Embree Compacted", "Компактный Embree"), &gCompilerMode.EmbreeBVHCompact);
		ImGui::Checkbox(Tr("Embree Robust", "Точный Embree"), &gCompilerMode.EmbreeBVHRobust);

		ImGui::Separator();

		ImGui::Checkbox(Tr("Clear temp files", "Очистить временные файлы"), &gCompilerMode.ClearTemp);
		ImGui::Checkbox(Tr("Skip THM", "Пропустить THM"), &gCompilerMode.SkipTHM);
		ImGui::Checkbox(Tr("Save cform to obj", "Экспорт CFORM в OBJ"), &SaveCForm);
		
		ImGui::Separator();
		ImGui::Text(Tr("Threads Max", "Макс. потоков"));

		if (ImGui::InputInt("##Threads Max", &gCompilerMode.ThreadsPerWork))
		{
			gCompilerMode.ThreadsPerWork = std::min((u32)gCompilerMode.ThreadsPerWork, CPU::ID.n_threads);
		}

		//ImGui::EndChild();
	}
	
}

void getStatusInfo(IterationStatus status, xr_string& text, ImVec4& textCol, char& icon)
{
	switch (status)
	{
	case Complete:
		text = Tr("Complete", "Готово");
		textCol = gCompilerAppearance.theme == 2 ? ImVec4(0.05f, 0.42f, 0.18f, 1.f) : ImVec4(0.f, 0.9f, 0.f, 1.f);

		icon = 'C';
		break;
	case InProgress:
		text = Tr("In Progress", "В работе");
		textCol = gCompilerAppearance.theme == 2 ? ImVec4(0.55f, 0.32f, 0.f, 1.f) : ImVec4(0.9f, 0.9f, 0.f, 1.f);

		icon = 'B';
		break;
	case Pending:
		text = Tr("Pending", "Ожидание");
		textCol = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

		icon = 'A';
		break;
	case Skip:
		text = Tr("Skip", "Пропуск");
		textCol = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

		icon = 'D';
		break;
	default:
		text = "";
		textCol = { 1,1,1,1 };

		icon = 'A';
		break;
	}
}

const ImVec4 getLogColor(char* text)
{
    if (gCompilerAppearance.theme == 2)
        return ImGui::GetStyleColorVec4(ImGuiCol_Text);
	if (text == nullptr || xr_strlen(text) == 0)
		return ImGui::GetStyleColorVec4(ImGuiCol_Text);

	xr_string TextEx = text;
	TextEx = TextEx.RemoveWhitespaces();
	size_t Pos = TextEx.find('|');

	while (Pos != xr_string::npos)
	{
		TextEx.erase(Pos, 1);
		Pos = TextEx.find('|');
	}

	char Word = TextEx[0];

	switch (Word)
	{
	case '~': return ImVec4(RGBAColor(248, 248, 49, 255));
	case '!': return ImVec4(RGBAColor(204, 102, 102, 255));
	case '@': return ImVec4(RGBAColor(125, 125, 241, 255));
	case '#': return ImVec4(RGBAColor(0, 222, 205, 155));
	case '%': return ImVec4(RGBAColor(202, 85, 219, 155));
	case '$': return ImVec4(RGBAColor(172, 172, 255, 255));
	case '*': return ImVec4(RGBAColor(248, 248, 49, 255));
	case '^': return ImVec4(RGBAColor(100, 246, 121, 255));
	case '&': return ImVec4(RGBAColor(255, 255, 0, 255));
	case '-': return ImVec4(RGBAColor(0, 255, 0, 255));
	case '+': return ImVec4(RGBAColor(84, 255, 255, 255));
	case '=': return ImVec4(RGBAColor(205, 205, 105, 255));
	case '/': return ImVec4(RGBAColor(146, 146, 252, 255));
	}

	return ImGui::GetStyleColorVec4(ImGuiCol_Text);
}

void RenderCompilerUI(int X, int Y)
{
	//static const char* levelName = "LevelTextName";

	// Set up the window
	ImGui::Begin("Compile Split Screen", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNavFocus);

	// Calculate sizes for the top and bottom parts
	ImVec2 windowSize = ImGui::GetContentRegionAvail();
	float topHeight = hideLogSection ? windowSize.y - 58.f : windowSize.y * 0.5f;

	// Top section
	ImGui::BeginChild("TopSection", ImVec2(windowSize.x, topHeight), true);

	// Level name
	xr_string Levels;

	for (auto& [Name, Selected] : gCompilerMode.Files)
	{
		if (Selected)
			Levels += (!Levels.empty() ? ", " : "") + Name;
	}
	ImGui::Text("%s", Levels.c_str());
	ImGui::Separator();

	ImVec4 phaseTextCol = { 78, 178, 98, 0.78 };


	if (ResizeMaximal)
	{
		if (X != 1400 || Y != 925)
		{
			SDL_SetWindowSize(g_AppInfo.Window, 1400, 925);
		}
	}
	else
	{
		if (X != 1000 || Y != 560)
		{
			SDL_SetWindowSize(g_AppInfo.Window, 1000, 560);
		}
	}
	
	int MAX_TRABS = 9;
	if (ResizeMaximal)
		MAX_TRABS = 10;

	// Table
	if (ImGui::BeginTable("IterationsTable", MAX_TRABS, ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedSame))
	{
 		if (ResizeMaximal)
		{
			ImGui::TableSetupColumn(" ", ImGuiTableColumnFlags_WidthFixed, 15.0f);
			ImGui::TableSetupColumn(Tr("Task", "Задача"), ImGuiTableColumnFlags_WidthFixed, 15.f);
			ImGui::TableSetupColumn(Tr("Phase", "Этап"), ImGuiTableColumnFlags_WidthFixed, 250.0f);
			ImGui::TableSetupColumn(Tr("Phase %", "Этап %"), ImGuiTableColumnFlags_WidthFixed, 40.f);
			ImGui::TableSetupColumn(Tr("Elapsed Time", "Прошло"), ImGuiTableColumnFlags_WidthFixed, 80.0f);
			ImGui::TableSetupColumn(Tr("Remain Time", "Осталось"), ImGuiTableColumnFlags_WidthFixed, 80.0f);
			ImGui::TableSetupColumn(Tr("Warnings", "Предупр."), ImGuiTableColumnFlags_WidthFixed, 25.0f);
			ImGui::TableSetupColumn(Tr("Status", "Статус"), ImGuiTableColumnFlags_WidthFixed, 50.f);
			ImGui::TableSetupColumn(Tr("Memory", "Память"), ImGuiTableColumnFlags_WidthFixed, 50.f);
 
			ImGui::TableSetupColumn(Tr("Status Description", "Описание"), ImGuiTableColumnFlags_WidthStretch);
		}
		else
		{
			ImGui::TableSetupColumn(" ", ImGuiTableColumnFlags_WidthFixed, 15.0f);
			ImGui::TableSetupColumn(Tr("Task", "Задача"), ImGuiTableColumnFlags_WidthFixed, 50.f);
			ImGui::TableSetupColumn(Tr("Phase", "Этап"), ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableSetupColumn(Tr("Phase %", "Этап %"), ImGuiTableColumnFlags_WidthFixed, 50.f);
			ImGui::TableSetupColumn(Tr("Elapsed Time", "Прошло"), ImGuiTableColumnFlags_WidthFixed, 80.0f);
			ImGui::TableSetupColumn(Tr("Remain Time", "Осталось"), ImGuiTableColumnFlags_WidthFixed, 80.0f);
			ImGui::TableSetupColumn(Tr("Warnings", "Предупр."), ImGuiTableColumnFlags_WidthFixed, 80.0f);
			ImGui::TableSetupColumn(Tr("Status", "Статус"), ImGuiTableColumnFlags_WidthFixed, 100.f);
			ImGui::TableSetupColumn(Tr("Memory", "Память"), ImGuiTableColumnFlags_WidthFixed, 100.f);
		}

		ImGui::TableHeadersRow();

		for (auto& row : GetIterationData())
		{

			xr_string rowStatus;
			ImVec4 rowStatusColor;

			char rowIcon;

			getStatusInfo(row.status, rowStatus, rowStatusColor, rowIcon);

			ImGui::TableNextRow();

			// Status icon

			ImGui::TableSetColumnIndex(0);
			ImGui::PushFont(gCompilerMode.CompilerIconsFont);
			ImGui::TextColored(rowStatusColor, "%c", rowIcon);
			ImGui::PopFont();

			// TASK
			ImGui::TableSetColumnIndex(1);
			ImGui::Text("%s", row.iterationName.c_str());

			// 
			ImGui::TableSetColumnIndex(3);
			ImGui::Text("%0.f", row.Persent * 100);

			ImGui::TableSetColumnIndex(6);
			ImGui::Text("%d", row.warnings);
			// Status text
			ImGui::TableSetColumnIndex(7);


			ImGui::TextColored(rowStatusColor, "%s", rowStatus.c_str());

			for (auto& phase : row.phases)
			{
				xr_string status;
				ImVec4 statusColor;
				char phaseIcon;

				getStatusInfo(phase.status, status, statusColor, phaseIcon);

				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(1);
				ImGui::PushFont(gCompilerMode.CompilerIconsFont);

				float column_width = ImGui::GetColumnWidth();
				float text_size = ImGui::CalcTextSize("A").x;
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + column_width - text_size);

				ImGui::TextColored(statusColor, "%c", phaseIcon);

				ImGui::PopFont();

				ImGui::TableSetColumnIndex(2);
				ImGui::TextColored(phaseTextCol, "%s", phase.PhaseName.c_str());
				//PHASE %
				auto pers = phase.PhasePersent;

				if (phase.status != Complete)
				{
					u32 dwCurrentTime = timeGetTime();
					u32 dwTimeDiff = dwCurrentTime - GetPhaseStartTime();
					u32 secElapsed = dwTimeDiff / 1000;
					u32 secRemain = u32(float(secElapsed) / pers) - secElapsed;

					phase.elapsed_time = secElapsed;
					if (pers > 0.005f)
						phase.remain_time = secRemain;
				}

				//
				if (phase.status == Complete) pers = 1;
				else if (pers > 1.f)	pers = 1;
				else if (pers < 0.f)	pers = 0;

				ImGui::TableSetColumnIndex(3);
				ImGui::TextColored(phaseTextCol, "%0.f", pers * 100);

				ImGui::TableSetColumnIndex(4);
				ImGui::TextColored(phaseTextCol, "%s", make_time(phase.elapsed_time).c_str());

				ImGui::TableSetColumnIndex(5);
				if (phase.status != Complete)
					ImGui::TextColored(phaseTextCol, "%s", (phase.remain_time == 0 ? Tr("Calculating...", "Расчёт…") : make_time(phase.remain_time).c_str()));

				ImGui::TableSetColumnIndex(7);

				ImGui::TextColored(statusColor, "%s", status.c_str());

				ImGui::TableSetColumnIndex(8);
				ImGui::Text("%u MB", u32 ( size_t( phase.used_memory/ 1024/ 1024) ) );

				if (ResizeMaximal)
				{
					ImGui::TableSetColumnIndex(9);
					ImGui::Text("%s", phase.AdditionalData.c_str());
				}
			}
		}

		if (autoScroll)
			ImGui::SetScrollY(ImGui::GetScrollMaxY());
		ImGui::EndTable();
	}

	ImGui::EndChild();
	 

	ImGui::Separator();
	ImGui::Text(Tr("Log", "Журнал"));

	ImGui::SameLine();

	const char* buttonText = (hideLogSection) ? "+" : "-";
	ImVec2 textSize = ImGui::CalcTextSize(buttonText);

	ImVec2 buttonSize = ImVec2(textSize.x + ImGui::GetStyle().FramePadding.x * 2,
		textSize.y + ImGui::GetStyle().FramePadding.y * 2);

	auto ZSize = ImGui::GetContentRegionAvail();

	ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ZSize.x - buttonSize.x);

	if (ImGui::Button(buttonText))
		hideLogSection = !hideLogSection;

	if (!hideLogSection && ImGui::BeginChild("LogSection", ImVec2(windowSize.x, windowSize.y - topHeight - (buttonSize.y * 2)-30), true))
	{
		ImGuiListClipper clipper;

		xrCriticalSectionGuard LogGuard(&csLog);

		clipper.Begin(GetLogVector().size());

		while (clipper.Step())
		{
			for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
			{
				auto& line = GetLogVector()[i];
				ImGui::TextColored(getLogColor((char*)line.c_str()), "%s", line.c_str());
			}
		}


		if (autoScroll)
			ImGui::SetScrollY(ImGui::GetScrollMaxY());

		ImGui::EndChild();
	}

	ImGui::Separator();

	if (ImGui::Button(autoScroll ? Tr("Disable Auto-Scroll", "Отключить автопрокрутку") : Tr("Enable Auto-Scroll", "Включить автопрокрутку")))
	{
		autoScroll = !autoScroll;
	}

	ImGui::SameLine();

	if (ImGui::Button(!ResizeMaximal ? Tr("Maximal resize", "Развернуть") : Tr("Minimal resize", "Свернуть")))
	{
		ResizeMaximal = !ResizeMaximal;
	}

	ImGui::SameLine();

	ImGui::TextColored( ImVec4{ 0, 0.9, 0, 1 }, "Memory usage: %u mb", GetHeapMemory() / 1024 / 1024);

	ImGui::SameLine();
	ImGui::Checkbox(Tr("Show Main", "Показать настройки сборки"), &ShowMainUI);

	ImGui::End();
}