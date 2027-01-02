#include "stdafx.h"
#include "xrUITheme.h"
#include "imgui_user.h"
#include "../../xrCore/SdkUiLanguage.h"

#define _game_fonts_ "$game_fonts$"

#include <fstream>
#include <json/json.hpp>
using json = nlohmann::json;

void LoadImGuiFont(const char* Font);
extern xr_string ImCurrentFont;

namespace
{
    int sdkLanguage = 0;
}

const char* SdkTr(const char* label)
{
    if (sdkLanguage != 1) return label;
    static const struct { const char* english; const char* russian; } strings[] = {
        {"Options", "Настройки"},
        {"Language", "Язык"},
        {"Theme", "Тема"},
        {"File", "Файл"},
        {"Scene", "Сцена"},
        {"Compile", "Сборка"},
        {"Make", "Подготовка"},
        {"Windows", "Окна"},
        {"Objects", "Объекты"},
        {"Images", "Изображения"},
        {"Image", "Изображение"},
        {"Sounds", "Звуки"},
        {"Help", "Справка"},
        {"Plugins", "Плагины"},
        {"Editors", "Редакторы"},
        {"Preview Object", "Объект предпросмотра"},
        {"Export", "Экспорт"},
        {"New", "Создать"},
        {"Open", "Открыть"},
        {"Open Recent", "Недавние файлы"},
        {"Save", "Сохранить"},
        {"Save As", "Сохранить как"},
        {"Save As...", "Сохранить как…"},
        {"Exit", "Выход"},
        {"Preferences", "Параметры"},
        {"Render", "Отрисовка"},
        {"Quality", "Качество"},
        {"Fill Mode", "Режим заливки"},
        {"Shader Mode", "Режим шейдеров"},
        {"Environment", "Окружение"},
        {"Coordinate Axes", "Оси координат"},
        {"Validate##list", "Проверить##list"},
        {"Geometry & Light", "Геометрия и свет"},
        {"Detail Object Light", "Свет травы и деталей"},
        {"AI-Map", "AI-сетка"},
        {"Spawn", "Спавн"},
        {"Only current level", "Только текущая карта"},
        {"All levels", "Все карты"},
        {"Select locations", "Выбрать локации"},
        {"Make All", "Подготовить всё"},
        {"Make Game", "Экспортировать игровые данные"},
        {"Make Details", "Подготовить траву и детали"},
        {"Make Puddles", "Подготовить лужи"},
        {"Make Hom", "Подготовить HOM"},
        {"Make SOM", "Подготовить SOM"},
        {"Make AI-Map (25 bit)", "Подготовить AI-сетку (25 бит)"},
        {"Make AI-Map (Legacy)", "Подготовить AI-сетку (старая)"},
        {"High", "Высокое"},
        {"Low", "Низкое"},
        {"Verify", "Проверить"},
        {"Mode-IX", "Mode-IX"},
        {"Dark", "Тёмная"},
        {"Light", "Светлая"},
        {"Classic", "Классическая"},
        {"Customize...", "Настроить…"},
        {"Theme Editor", "Редактор темы"},
        {"Main Colors", "Основные цвета"},
        {"Text Colors", "Цвета текста"},
        {"Frames & Borders", "Рамки и границы"},
        {"Buttons", "Кнопки"},
        {"Headers", "Заголовки"},
        {"Window Titles", "Заголовки окон"},
        {"Scrollbars", "Полосы прокрутки"},
        {"Sliders", "Ползунки"},
        {"Checkboxes & Radio", "Флажки и переключатели"},
        {"Separators", "Разделители"},
        {"Resize Grips", "Маркеры размера"},
        {"Tables", "Таблицы"},
        {"Other", "Прочее"},
        {"Paddings", "Отступы"},
        {"Default", "По умолчанию"},
        {"Save to...", "Экспорт…"},
        {"Load from...", "Импорт…"},
        {"About...", "О программе…"},
        {"Axis", "Оси"},
        {"Batch Convert...", "Пакетная конвертация…"},
        {"Cheack New Textures", "Проверить новые текстуры"},
        {"Check New Textures", "Проверить новые текстуры"},
        {"Clear", "Очистить"},
        {"Clear Debug Draw", "Очистить отладочную отрисовку"},
        {"Clear Error List", "Очистить список ошибок"},
        {"Clear List", "Очистить список"},
        {"Clip Editor", "Редактор клипов"},
        {"Compact", "Упаковать"},
        {"Cube", "Куб"},
        {"Custom...", "Настроить…"},
        {"Draw Grid", "Показывать сетку"},
        {"Draw Safe Rect", "Безопасная область кадра"},
        {"Edged Faces", "Показывать рёбра"},
        {"Edit minimap", "Редактировать мини-карту"},
        {"Export C++...", "Экспорт C++…"},
        {"Export DM...", "Экспорт DM…"},
        {"Export Error List", "Экспорт списка ошибок"},
        {"Export OBJ...", "Экспорт OBJ…"},
        {"Export OGF...", "Экспорт OGF…"},
        {"Export OMF...", "Экспорт OMF…"},
        {"Export as archive", "Экспорт в архив"},
        {"Export entire Scene as Obj", "Экспорт сцены в OBJ"},
        {"Export selection as Obj", "Экспорт выбранного в OBJ"},
        {"Filter Linear", "Линейный фильтр"},
        {"Flat", "Плоское затенение"},
        {"Fog", "Туман"},
        {"Gouraud", "Затенение Гуро"},
        {"Highlight Texture", "Подсветить текстуру"},
        {"Image Editor", "Редактор изображений"},
        {"Import Error List", "Импорт списка ошибок"},
        {"Import xrAI Error List", "Импорт ошибок xrAI"},
        {"Import...", "Импорт…"},
        {"Library Editor", "Редактор библиотеки"},
        {"Light Anim Editor", "Анимация освещения"},
        {"Load", "Загрузить"},
        {"Load .xr", "Загрузить .xr"},
        {"Log", "Журнал"},
        {"Macro Editor", "Редактор макросов"},
        {"Minimap Editor", "Редактор мини-карты"},
        {"Multi Rename", "Пакетное переименование"},
        {"Multi Replace", "Пакетная замена"},
        {"Mute Sounds", "Выключить звук"},
        {"None", "Нет"},
        {"Object List", "Список объектов"},
        {"Objects Tools", "Инструменты объектов"},
        {"Open Selection", "Открыть выбранное"},
        {"Optimize Motions", "Оптимизировать анимации"},
        {"Point", "Точки"},
        {"Post Process", "Постобработка"},
        {"Properties", "Свойства"},
        {"Quit", "Выход"},
        {"Real Time", "В реальном времени"},
        {"Refresh Environment Geometry", "Обновить геометрию окружения"},
        {"Refresh Environment Library", "Обновить библиотеку окружения"},
        {"Reinit", "Переинициализировать"},
        {"Reload", "Перезагрузить"},
        {"Reload Textures", "Перезагрузить текстуры"},
        {"Save .xr", "Сохранить .xr"},
        {"Save As ...", "Сохранить как…"},
        {"Save as ...", "Сохранить как…"},
        {"Save Selection", "Сохранить выбранное"},
        {"Snap List", "Список привязок"},
        {"Solid", "Сплошное"},
        {"Sound Editor", "Редактор звука"},
        {"Stats", "Статистика"},
        {"Summary Info", "Сводка"},
        {"Sync THM", "Синхронизировать THM"},
        {"Synchronize Sounds (Hard)", "Полная синхронизация звука"},
        {"Synchronize Sounds (Soft)", "Быстрая синхронизация звука"},
        {"Synchronize Textures", "Синхронизировать текстуры"},
        {"Textures", "Текстуры"},
        {"Validate", "Проверить"},
        {"Wiki", "Вики"},
        {"Wireframe", "Каркас"},
        {"World Properties", "Свойства мира"},
    };
    for (const auto& item : strings)
        if (xr_strcmp(item.english, label) == 0) return item.russian;
    return label;
}

void DrawSdkOptions()
{
    if (ImGui::BeginMenu(SdkTr("Language")))
    {
        if (ImGui::MenuItem("English", nullptr, sdkLanguage == 0))
        {
            sdkLanguage = 0;
            ModeIX::WriteSdkLanguage(sdkLanguage);
        }
        if (ImGui::MenuItem("Русский", nullptr, sdkLanguage == 1))
        {
            sdkLanguage = 1;
            ModeIX::WriteSdkLanguage(sdkLanguage);
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(SdkTr("Theme")))
    {
        auto& theme = CUIThemeManager::Get();
        const char* presets[] = {"Mode-IX", "Dark", "Light", "Classic"};
        for (unsigned i = 0; i != 4; ++i)
        {
            if (!ImGui::MenuItem(SdkTr(presets[i]))) continue;
            if (i == 2) ImGui::StyleColorsLight();
            else if (i == 3) ImGui::StyleColorsClassic();
            else
            {
                ImGui::StyleColorsDark();
                if (i == 0) XRay::ImGui::MakeEditorTheme();
            }
            theme.log_color_default = ImGui::GetStyleColorVec4(ImGuiCol_Text);
            theme.log_color_error = i == 2 ? ImVec4(.65f, .1f, .12f, 1.f) : ImVec4(1.f, .4f, .4f, 1.f);
            theme.log_color_warning = i == 2 ? ImVec4(.48f, .31f, .02f, 1.f) : ImVec4(1.f, .9f, .3f, 1.f);
            theme.log_color_debug = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
            theme.Save();
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SdkTr("Customize..."))) theme.Show(true);
        ImGui::EndMenu();
    }
    ImGui::Separator();
}

CUIThemeManager::CUIThemeManager()
{
	bOpen = false;
}

CUIThemeManager& CUIThemeManager::Get()
{
	static CUIThemeManager Instance;

	return Instance;
}

void CUIThemeManager::Draw()
{
	if (!bOpen)
		return;

	const xr_string title = xr_string(SdkTr("Theme Editor")) + "###Theme Editor";
	if (ImGui::Begin(title.c_str(), &bOpen))
	{
		IsDocked = ImGui::IsWindowDocked();
		IsFocused = ImGui::IsWindowFocused();

		ImVec4* colors = ImGui::GetStyle().Colors;
		ImVec2 button_size = ImVec2(100.0f, 20.0f);

		ImGui::BeginChild("Theme", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() - 10), true);
		{
			// Main Colors
			ImGui::SeparatorText(SdkTr("Main Colors"));
			ImGui::ColorEdit4("Window Background", (float*)&colors[ImGuiCol_WindowBg]);
			ImGui::ColorEdit4("Child Background", (float*)&colors[ImGuiCol_ChildBg]);
			ImGui::ColorEdit4("Popup Background", (float*)&colors[ImGuiCol_PopupBg]);
			ImGui::ColorEdit4("Menu Bar Background", (float*)&colors[ImGuiCol_MenuBarBg]);

			// Text
			ImGui::SeparatorText(SdkTr("Text Colors"));
			ImGui::ColorEdit4("Text", (float*)&colors[ImGuiCol_Text]);
			ImGui::ColorEdit4("Text Disabled", (float*)&colors[ImGuiCol_TextDisabled]);
			ImGui::ColorEdit4("Text Selected BG", (float*)&colors[ImGuiCol_TextSelectedBg]);
			ImGui::ColorEdit4("Text Link", (float*)&colors[ImGuiCol_TextLink]);

			// Frames & Borders
			ImGui::SeparatorText(SdkTr("Frames & Borders"));
			ImGui::ColorEdit4("Frame Background", (float*)&colors[ImGuiCol_FrameBg]);
			ImGui::ColorEdit4("Frame Hovered", (float*)&colors[ImGuiCol_FrameBgHovered]);
			ImGui::ColorEdit4("Frame Active", (float*)&colors[ImGuiCol_FrameBgActive]);
			ImGui::ColorEdit4("Border", (float*)&colors[ImGuiCol_Border]);
			ImGui::ColorEdit4("Border Shadow", (float*)&colors[ImGuiCol_BorderShadow]);

			// Buttons
			ImGui::SeparatorText(SdkTr("Buttons"));
			ImGui::ColorEdit4("Button", (float*)&colors[ImGuiCol_Button]);
			ImGui::ColorEdit4("Button Hovered", (float*)&colors[ImGuiCol_ButtonHovered]);
			ImGui::ColorEdit4("Button Active", (float*)&colors[ImGuiCol_ButtonActive]);

			// Headers
			ImGui::SeparatorText(SdkTr("Headers"));
			ImGui::ColorEdit4("Header", (float*)&colors[ImGuiCol_Header]);
			ImGui::ColorEdit4("Header Hovered", (float*)&colors[ImGuiCol_HeaderHovered]);
			ImGui::ColorEdit4("Header Active", (float*)&colors[ImGuiCol_HeaderActive]);

			// Titles
			ImGui::SeparatorText(SdkTr("Window Titles"));
			ImGui::ColorEdit4("Title Background", (float*)&colors[ImGuiCol_TitleBg]);
			ImGui::ColorEdit4("Title Active", (float*)&colors[ImGuiCol_TitleBgActive]);
			ImGui::ColorEdit4("Title Collapsed", (float*)&colors[ImGuiCol_TitleBgCollapsed]);

			// Scrollbars
			ImGui::SeparatorText(SdkTr("Scrollbars"));
			ImGui::ColorEdit4("Scrollbar Background", (float*)&colors[ImGuiCol_ScrollbarBg]);
			ImGui::ColorEdit4("Scrollbar Grab", (float*)&colors[ImGuiCol_ScrollbarGrab]);
			ImGui::ColorEdit4("Scrollbar Grab Hovered", (float*)&colors[ImGuiCol_ScrollbarGrabHovered]);
			ImGui::ColorEdit4("Scrollbar Grab Active", (float*)&colors[ImGuiCol_ScrollbarGrabActive]);

			// Sliders
			ImGui::SeparatorText(SdkTr("Sliders"));
			ImGui::ColorEdit4("Slider Grab", (float*)&colors[ImGuiCol_SliderGrab]);
			ImGui::ColorEdit4("Slider Grab Active", (float*)&colors[ImGuiCol_SliderGrabActive]);

			// Checkboxes & Radio Buttons
			ImGui::SeparatorText(SdkTr("Checkboxes & Radio"));
			ImGui::ColorEdit4("Check Mark", (float*)&colors[ImGuiCol_CheckMark]);

			// Separators
			ImGui::SeparatorText(SdkTr("Separators"));
			ImGui::ColorEdit4("Separator", (float*)&colors[ImGuiCol_Separator]);
			ImGui::ColorEdit4("Separator Hovered", (float*)&colors[ImGuiCol_SeparatorHovered]);
			ImGui::ColorEdit4("Separator Active", (float*)&colors[ImGuiCol_SeparatorActive]);

			// Resize Grips
			ImGui::SeparatorText(SdkTr("Resize Grips"));
			ImGui::ColorEdit4("Resize Grip", (float*)&colors[ImGuiCol_ResizeGrip]);
			ImGui::ColorEdit4("Resize Grip Hovered", (float*)&colors[ImGuiCol_ResizeGripHovered]);
			ImGui::ColorEdit4("Resize Grip Active", (float*)&colors[ImGuiCol_ResizeGripActive]);

			// Tables
			ImGui::SeparatorText(SdkTr("Tables"));
			ImGui::ColorEdit4("Table Header", (float*)&colors[ImGuiCol_TableHeaderBg]);
			ImGui::ColorEdit4("Table Border Strong", (float*)&colors[ImGuiCol_TableBorderStrong]);
			ImGui::ColorEdit4("Table Border Light", (float*)&colors[ImGuiCol_TableBorderLight]);
			ImGui::ColorEdit4("Table Row BG", (float*)&colors[ImGuiCol_TableRowBg]);
			ImGui::ColorEdit4("Table Row BG Alt", (float*)&colors[ImGuiCol_TableRowBgAlt]);

			// Tabs
			ImGui::SeparatorText("Tabs");
			ImGui::ColorEdit4("Tab", (float*)&colors[ImGuiCol_Tab]);
			ImGui::ColorEdit4("Tab Hovered", (float*)&colors[ImGuiCol_TabHovered]);
			ImGui::ColorEdit4("Tab Selected", (float*)&colors[ImGuiCol_TabSelected]);
			ImGui::ColorEdit4("Tab Unfocused", (float*)&colors[ImGuiCol_TabUnfocused]);
			ImGui::ColorEdit4("Tab Selected Unfocused", (float*)&colors[ImGuiCol_TabUnfocusedActive]);

			// Plots
			ImGui::SeparatorText("Plots");
			ImGui::ColorEdit4("Plot Lines", (float*)&colors[ImGuiCol_PlotLines]);
			ImGui::ColorEdit4("Plot Lines Hovered", (float*)&colors[ImGuiCol_PlotLinesHovered]);
			ImGui::ColorEdit4("Plot Histogram", (float*)&colors[ImGuiCol_PlotHistogram]);
			ImGui::ColorEdit4("Plot Histogram Hovered", (float*)&colors[ImGuiCol_PlotHistogramHovered]);

			// Navigation
			ImGui::SeparatorText("Navigation");
			ImGui::ColorEdit4("Nav Cursor", (float*)&colors[ImGuiCol_NavCursor]);
			ImGui::ColorEdit4("Nav Highlight", (float*)&colors[ImGuiCol_NavWindowingHighlight]);
			ImGui::ColorEdit4("Nav Dim Background", (float*)&colors[ImGuiCol_NavWindowingDimBg]);

			// Docking
			ImGui::SeparatorText("Docking");
			ImGui::ColorEdit4("Docking Preview", (float*)&colors[ImGuiCol_DockingPreview]);
			ImGui::ColorEdit4("Docking Empty BG", (float*)&colors[ImGuiCol_DockingEmptyBg]);

			// Tree Nodes
			ImGui::SeparatorText("Tree Nodes");
			ImGui::ColorEdit4("Tree Lines", (float*)&colors[ImGuiCol_TreeLines]);

			// Drag & Drop
			ImGui::SeparatorText("Drag & Drop");
			ImGui::ColorEdit4("Drag Drop Target", (float*)&colors[ImGuiCol_DragDropTarget]);

			// Modal
			ImGui::SeparatorText("Modal Windows");
			ImGui::ColorEdit4("Modal Dim Background", (float*)&colors[ImGuiCol_ModalWindowDimBg]);

			// Input Text
			ImGui::SeparatorText("Input Text");
			ImGui::ColorEdit4("Text Cursor", (float*)&colors[ImGuiCol_InputTextCursor]);

			// Log Messages
			ImGui::SeparatorText("Log Messages");
			ImGui::ColorEdit4("Error", (float*)&log_color_error);
			ImGui::ColorEdit4("Warning", (float*)&log_color_warning);
			ImGui::ColorEdit4("Debug", (float*)&log_color_debug);
			ImGui::ColorEdit4("Default", (float*)&log_color_default);

			ImGui::SeparatorText("Fonts");
			FS_FileSet Files;
			string_path Fonts = {};
			FS.update_path(Fonts, _game_fonts_, "editors\\");
			FS.file_list(Files, Fonts, 1, "*.ttf");

			if (ImGui::BeginCombo("Main font", ImCurrentFont.data()))
			{
				for (auto& File : Files)
				{
					xr_string FileName = xr_path(File.name).xfilename();
					bool is_selected = (ImCurrentFont == FileName);
					if (ImGui::Selectable(FileName.c_str(), is_selected))
					{
						LoadImGuiFont(FileName.c_str());
					}

					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			ImGui::SeparatorText(SdkTr("Other"));
			ImGui::PushItemWidth(150);
			ImGui::SliderFloat("Active window transparent", &TransparentDefault, 0.1f, 1.f, "%.1f");
			ImGui::SliderFloat("Inactive window transparent", &TransparentUnfocused, 0.1f, 1.f, "%.1f");
			ImGui::PopItemWidth();

			ImGui::SeparatorText(SdkTr("Paddings"));
			ImGui::PushItemWidth(150);

			ImGuiStyle& style = ImGui::GetStyle();
			ImGui::SliderFloat("Cell Padding X", &style.CellPadding.x, 0.f, 10.f, "%.1f");
			ImGui::SliderFloat("Cell Padding Y", &style.CellPadding.y, 0.f, 10.f, "%.1f");


			if (!IsDocked)
				IsDocked = ImGui::IsWindowDocked();
			if (!IsFocused)
				IsFocused = ImGui::IsWindowFocused();
		}
		ImGui::EndChild();
		ImGui::Spacing();

		if (ImGui::Button(SdkTr("Default"), button_size))
		{
			InitDefault(true);
		}
		ImGui::SameLine();
		if (ImGui::Button(SdkTr("Save to..."), button_size))
		{
			SaveTo();
		}
		ImGui::SameLine();
		if (ImGui::Button(SdkTr("Load from..."), button_size))
		{
			LoadFrom();
		}
	}
	ImGui::End();
}

void CUIThemeManager::InitDefault(bool Forced)
{
	ImVec4* colors = ImGui::GetStyle().Colors;

	sdkLanguage = ModeIX::ReadSdkLanguage();
	Load();
	if (!Forced && IsLoaded)
	{
		IsLoaded = true;
		return;
	}

	XRay::ImGui::MakeEditorTheme();

	log_color_default = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
	log_color_error = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
	log_color_warning = ImVec4(1.00f, 1.00f, 0.00f, 1.00f);
	log_color_debug = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);

	IsLoaded = true;
}

void CUIThemeManager::Show(bool value)
{
	bOpen = value;
}

#define FastJSonReadImColor(color) \
{ \
	if (!JSONData["Theme"].contains(#color))\
		return; \
	\
	float r = JSONData["Theme"][#color]["r"];\
	float g = JSONData["Theme"][#color]["g"];\
	float b = JSONData["Theme"][#color]["b"];\
	float a = JSONData["Theme"][#color]["a"];\
	\
	colors[color].x = r; \
	colors[color].y = g; \
	colors[color].z = b; \
	colors[color].w = a; \
} \

#define FastJSonReadImColorAlt(color) \
{ \
	if (!JSONData["Theme"].contains(#color))\
		return; \
	\
	float r = JSONData["Theme"][#color]["r"];\
	float g = JSONData["Theme"][#color]["g"];\
	float b = JSONData["Theme"][#color]["b"];\
	float a = JSONData["Theme"][#color]["a"];\
	\
	color.x = r; \
	color.y = g; \
	color.z = b; \
	color.w = a; \
} \

#define FastJSonWriteImColor(color) \
{ \
	JSONData["Theme"][#color]["r"] = colors[color].x;\
	JSONData["Theme"][#color]["g"] = colors[color].y;\
	JSONData["Theme"][#color]["b"] = colors[color].z;\
	JSONData["Theme"][#color]["a"] = colors[color].w;\
} \

#define FastJSonWriteImColorAlt(color) \
{ \
	JSONData["Theme"][#color]["r"] = color.x;\
	JSONData["Theme"][#color]["g"] = color.y;\
	JSONData["Theme"][#color]["b"] = color.z;\
	JSONData["Theme"][#color]["a"] = color.w;\
} \

void CUIThemeManager::Save()
{
	if (!IsLoaded)
		return;

	json JSONData = {};
	ImGuiStyle& style = ImGui::GetStyle();
	ImVec4* colors = style.Colors;
	// Original order with additions
	FastJSonWriteImColor(ImGuiCol_WindowBg);
	FastJSonWriteImColor(ImGuiCol_ChildBg);
	FastJSonWriteImColor(ImGuiCol_MenuBarBg);
	FastJSonWriteImColor(ImGuiCol_Text);
	FastJSonWriteImColor(ImGuiCol_TextDisabled);
	FastJSonWriteImColor(ImGuiCol_TextSelectedBg);
	FastJSonWriteImColor(ImGuiCol_TextLink);
	FastJSonWriteImColor(ImGuiCol_TableHeaderBg);
	FastJSonWriteImColor(ImGuiCol_TableBorderStrong);
	FastJSonWriteImColor(ImGuiCol_TableBorderLight);
	FastJSonWriteImColor(ImGuiCol_TableRowBg);
	FastJSonWriteImColor(ImGuiCol_TableRowBgAlt);
	FastJSonWriteImColor(ImGuiCol_FrameBg);
	FastJSonWriteImColor(ImGuiCol_FrameBgHovered);
	FastJSonWriteImColor(ImGuiCol_FrameBgActive);
	FastJSonWriteImColor(ImGuiCol_CheckMark);
	FastJSonWriteImColor(ImGuiCol_Border);
	FastJSonWriteImColor(ImGuiCol_BorderShadow);
	FastJSonWriteImColor(ImGuiCol_TitleBg);
	FastJSonWriteImColor(ImGuiCol_TitleBgActive);
	FastJSonWriteImColor(ImGuiCol_TitleBgCollapsed);
	FastJSonWriteImColor(ImGuiCol_Tab);
	FastJSonWriteImColor(ImGuiCol_TabHovered);
	FastJSonWriteImColor(ImGuiCol_TabActive);
	FastJSonWriteImColor(ImGuiCol_TabUnfocused);
	FastJSonWriteImColor(ImGuiCol_TabUnfocusedActive);
	FastJSonWriteImColor(ImGuiCol_TabSelected);
	FastJSonWriteImColor(ImGuiCol_TabSelectedOverline);
	FastJSonWriteImColor(ImGuiCol_TabDimmed);
	FastJSonWriteImColor(ImGuiCol_TabDimmedSelected);
	FastJSonWriteImColor(ImGuiCol_TabDimmedSelectedOverline);
	FastJSonWriteImColor(ImGuiCol_Button);
	FastJSonWriteImColor(ImGuiCol_ButtonHovered);
	FastJSonWriteImColor(ImGuiCol_ButtonActive);
	FastJSonWriteImColor(ImGuiCol_Header);
	FastJSonWriteImColor(ImGuiCol_HeaderHovered);
	FastJSonWriteImColor(ImGuiCol_HeaderActive);
	FastJSonWriteImColor(ImGuiCol_PopupBg);
	FastJSonWriteImColor(ImGuiCol_Separator);
	FastJSonWriteImColor(ImGuiCol_SeparatorHovered);
	FastJSonWriteImColor(ImGuiCol_SeparatorActive);
	FastJSonWriteImColor(ImGuiCol_ResizeGrip);
	FastJSonWriteImColor(ImGuiCol_ResizeGripHovered);
	FastJSonWriteImColor(ImGuiCol_ResizeGripActive);
	FastJSonWriteImColor(ImGuiCol_ScrollbarBg);
	FastJSonWriteImColor(ImGuiCol_ScrollbarGrab);
	FastJSonWriteImColor(ImGuiCol_ScrollbarGrabHovered);
	FastJSonWriteImColor(ImGuiCol_ScrollbarGrabActive);
	FastJSonWriteImColor(ImGuiCol_SliderGrab);
	FastJSonWriteImColor(ImGuiCol_SliderGrabActive);
	FastJSonWriteImColor(ImGuiCol_InputTextCursor);
	FastJSonWriteImColor(ImGuiCol_DockingPreview);
	FastJSonWriteImColor(ImGuiCol_DockingEmptyBg);
	FastJSonWriteImColor(ImGuiCol_PlotLines);
	FastJSonWriteImColor(ImGuiCol_PlotLinesHovered);
	FastJSonWriteImColor(ImGuiCol_PlotHistogram);
	FastJSonWriteImColor(ImGuiCol_PlotHistogramHovered);
	FastJSonWriteImColor(ImGuiCol_TreeLines);
	FastJSonWriteImColor(ImGuiCol_DragDropTarget);
	FastJSonWriteImColor(ImGuiCol_NavCursor);
	FastJSonWriteImColor(ImGuiCol_NavWindowingHighlight);
	FastJSonWriteImColor(ImGuiCol_NavWindowingDimBg);
	FastJSonWriteImColor(ImGuiCol_ModalWindowDimBg);
	FastJSonWriteImColorAlt(log_color_default);
	FastJSonWriteImColorAlt(log_color_error);
	FastJSonWriteImColorAlt(log_color_warning);
	FastJSonWriteImColorAlt(log_color_debug);

	JSONData["Theme"]["ActiveAlpha"] = TransparentDefault;
	JSONData["Theme"]["InactiveAlpha"] = TransparentUnfocused;
	JSONData["Theme"]["Font"] = ImCurrentFont;
	JSONData["Theme"]["CellPadding"] = { style.CellPadding.x, style.CellPadding.y };

	string_path jfn;
	FS.update_path(jfn, "$app_data_root$", EFS.ChangeFileExt("editor_theme", ".json").c_str());

	std::ofstream o(jfn);
	o << JSONData;
}


void CUIThemeManager::SaveTo()
{
	if (!IsLoaded)
		return;

	xr_string jfn;
	if (EFS.GetSaveName("$themes$", jfn, 0, 6, "*.json"))
	{
		json JSONData = {};
		ImGuiStyle& style = ImGui::GetStyle();
		ImVec4* colors = style.Colors;
		// Original order with additions
		FastJSonWriteImColor(ImGuiCol_WindowBg);
		FastJSonWriteImColor(ImGuiCol_ChildBg);
		FastJSonWriteImColor(ImGuiCol_MenuBarBg);
		FastJSonWriteImColor(ImGuiCol_Text);
		FastJSonWriteImColor(ImGuiCol_TextDisabled);
		FastJSonWriteImColor(ImGuiCol_TextSelectedBg);
		FastJSonWriteImColor(ImGuiCol_TextLink);
		FastJSonWriteImColor(ImGuiCol_TableHeaderBg);
		FastJSonWriteImColor(ImGuiCol_TableBorderStrong);
		FastJSonWriteImColor(ImGuiCol_TableBorderLight);
		FastJSonWriteImColor(ImGuiCol_TableRowBg);
		FastJSonWriteImColor(ImGuiCol_TableRowBgAlt);
		FastJSonWriteImColor(ImGuiCol_FrameBg);
		FastJSonWriteImColor(ImGuiCol_FrameBgHovered);
		FastJSonWriteImColor(ImGuiCol_FrameBgActive);
		FastJSonWriteImColor(ImGuiCol_CheckMark);
		FastJSonWriteImColor(ImGuiCol_Border);
		FastJSonWriteImColor(ImGuiCol_BorderShadow);
		FastJSonWriteImColor(ImGuiCol_TitleBg);
		FastJSonWriteImColor(ImGuiCol_TitleBgActive);
		FastJSonWriteImColor(ImGuiCol_TitleBgCollapsed);
		FastJSonWriteImColor(ImGuiCol_Tab);
		FastJSonWriteImColor(ImGuiCol_TabHovered);
		FastJSonWriteImColor(ImGuiCol_TabActive);
		FastJSonWriteImColor(ImGuiCol_TabUnfocused);
		FastJSonWriteImColor(ImGuiCol_TabUnfocusedActive);
		FastJSonWriteImColor(ImGuiCol_TabSelected);
		FastJSonWriteImColor(ImGuiCol_TabSelectedOverline);
		FastJSonWriteImColor(ImGuiCol_TabDimmed);
		FastJSonWriteImColor(ImGuiCol_TabDimmedSelected);
		FastJSonWriteImColor(ImGuiCol_TabDimmedSelectedOverline);
		FastJSonWriteImColor(ImGuiCol_Button);
		FastJSonWriteImColor(ImGuiCol_ButtonHovered);
		FastJSonWriteImColor(ImGuiCol_ButtonActive);
		FastJSonWriteImColor(ImGuiCol_Header);
		FastJSonWriteImColor(ImGuiCol_HeaderHovered);
		FastJSonWriteImColor(ImGuiCol_HeaderActive);
		FastJSonWriteImColor(ImGuiCol_PopupBg);
		FastJSonWriteImColor(ImGuiCol_Separator);
		FastJSonWriteImColor(ImGuiCol_SeparatorHovered);
		FastJSonWriteImColor(ImGuiCol_SeparatorActive);
		FastJSonWriteImColor(ImGuiCol_ResizeGrip);
		FastJSonWriteImColor(ImGuiCol_ResizeGripHovered);
		FastJSonWriteImColor(ImGuiCol_ResizeGripActive);
		FastJSonWriteImColor(ImGuiCol_ScrollbarBg);
		FastJSonWriteImColor(ImGuiCol_ScrollbarGrab);
		FastJSonWriteImColor(ImGuiCol_ScrollbarGrabHovered);
		FastJSonWriteImColor(ImGuiCol_ScrollbarGrabActive);
		FastJSonWriteImColor(ImGuiCol_SliderGrab);
		FastJSonWriteImColor(ImGuiCol_SliderGrabActive);
		FastJSonWriteImColor(ImGuiCol_InputTextCursor);
		FastJSonWriteImColor(ImGuiCol_DockingPreview);
		FastJSonWriteImColor(ImGuiCol_DockingEmptyBg);
		FastJSonWriteImColor(ImGuiCol_PlotLines);
		FastJSonWriteImColor(ImGuiCol_PlotLinesHovered);
		FastJSonWriteImColor(ImGuiCol_PlotHistogram);
		FastJSonWriteImColor(ImGuiCol_PlotHistogramHovered);
		FastJSonWriteImColor(ImGuiCol_TreeLines);
		FastJSonWriteImColor(ImGuiCol_DragDropTarget);
		FastJSonWriteImColor(ImGuiCol_NavCursor);
		FastJSonWriteImColor(ImGuiCol_NavWindowingHighlight);
		FastJSonWriteImColor(ImGuiCol_NavWindowingDimBg);
		FastJSonWriteImColor(ImGuiCol_ModalWindowDimBg);
		FastJSonWriteImColorAlt(log_color_default);
		FastJSonWriteImColorAlt(log_color_error);
		FastJSonWriteImColorAlt(log_color_warning);
		FastJSonWriteImColorAlt(log_color_debug);

		JSONData["Theme"]["ActiveAlpha"] = TransparentDefault;
		JSONData["Theme"]["InactiveAlpha"] = TransparentUnfocused;
		JSONData["Theme"]["Font"] = ImCurrentFont;
		JSONData["Theme"]["CellPadding"] = { style.CellPadding.x, style.CellPadding.y };


		std::ofstream o(jfn.c_str());
		o << JSONData;
	}
}


void CUIThemeManager::LoadFrom()
{
	json JSONData = {};
	xr_string jfn;
	if (EFS.GetOpenName("$themes$", jfn, false, NULL, 6, "*.json"))
	{
		std::ifstream f(jfn.c_str());
		f >> JSONData;

		if (!JSONData.contains("Theme"))
		{
			return;
		}

		ImGuiStyle& style = ImGui::GetStyle();
		ImVec4* colors = style.Colors;

		FastJSonReadImColor(ImGuiCol_WindowBg);
		FastJSonReadImColor(ImGuiCol_ChildBg);
		FastJSonReadImColor(ImGuiCol_PopupBg);
		FastJSonReadImColor(ImGuiCol_MenuBarBg);
		FastJSonReadImColor(ImGuiCol_Text);
		FastJSonReadImColor(ImGuiCol_TextDisabled);
		FastJSonReadImColor(ImGuiCol_TextSelectedBg);
		FastJSonReadImColor(ImGuiCol_TextLink);
		FastJSonReadImColor(ImGuiCol_FrameBg);
		FastJSonReadImColor(ImGuiCol_FrameBgHovered);
		FastJSonReadImColor(ImGuiCol_FrameBgActive);
		FastJSonReadImColor(ImGuiCol_Border);
		FastJSonReadImColor(ImGuiCol_BorderShadow);
		FastJSonReadImColor(ImGuiCol_TitleBg);
		FastJSonReadImColor(ImGuiCol_TitleBgActive);
		FastJSonReadImColor(ImGuiCol_TitleBgCollapsed);
		FastJSonReadImColor(ImGuiCol_ScrollbarBg);
		FastJSonReadImColor(ImGuiCol_ScrollbarGrab);
		FastJSonReadImColor(ImGuiCol_ScrollbarGrabHovered);
		FastJSonReadImColor(ImGuiCol_ScrollbarGrabActive);
		FastJSonReadImColor(ImGuiCol_SliderGrab);
		FastJSonReadImColor(ImGuiCol_SliderGrabActive);
		FastJSonReadImColor(ImGuiCol_CheckMark);
		FastJSonReadImColor(ImGuiCol_Button);
		FastJSonReadImColor(ImGuiCol_ButtonHovered);
		FastJSonReadImColor(ImGuiCol_ButtonActive);
		FastJSonReadImColor(ImGuiCol_Header);
		FastJSonReadImColor(ImGuiCol_HeaderHovered);
		FastJSonReadImColor(ImGuiCol_HeaderActive);
		FastJSonReadImColor(ImGuiCol_Separator);
		FastJSonReadImColor(ImGuiCol_SeparatorHovered);
		FastJSonReadImColor(ImGuiCol_SeparatorActive);
		FastJSonReadImColor(ImGuiCol_ResizeGrip);
		FastJSonReadImColor(ImGuiCol_ResizeGripHovered);
		FastJSonReadImColor(ImGuiCol_ResizeGripActive);
		FastJSonReadImColor(ImGuiCol_InputTextCursor);
		FastJSonReadImColor(ImGuiCol_Tab);
		FastJSonReadImColor(ImGuiCol_TabHovered);
		FastJSonReadImColor(ImGuiCol_TabActive);
		FastJSonReadImColor(ImGuiCol_TabUnfocused);
		FastJSonReadImColor(ImGuiCol_TabUnfocusedActive);
		FastJSonReadImColor(ImGuiCol_TabSelected);
		FastJSonReadImColor(ImGuiCol_TabSelectedOverline);
		FastJSonReadImColor(ImGuiCol_TabDimmed);
		FastJSonReadImColor(ImGuiCol_TabDimmedSelected);
		FastJSonReadImColor(ImGuiCol_TabDimmedSelectedOverline);
		FastJSonReadImColor(ImGuiCol_DockingPreview);
		FastJSonReadImColor(ImGuiCol_DockingEmptyBg);
		FastJSonReadImColor(ImGuiCol_TableHeaderBg);
		FastJSonReadImColor(ImGuiCol_TableBorderStrong);
		FastJSonReadImColor(ImGuiCol_TableBorderLight);
		FastJSonReadImColor(ImGuiCol_TableRowBg);
		FastJSonReadImColor(ImGuiCol_TableRowBgAlt);
		FastJSonReadImColor(ImGuiCol_PlotLines);
		FastJSonReadImColor(ImGuiCol_PlotLinesHovered);
		FastJSonReadImColor(ImGuiCol_PlotHistogram);
		FastJSonReadImColor(ImGuiCol_PlotHistogramHovered);
		FastJSonReadImColor(ImGuiCol_TreeLines);
		FastJSonReadImColor(ImGuiCol_DragDropTarget);
		FastJSonReadImColor(ImGuiCol_NavCursor);
		FastJSonReadImColor(ImGuiCol_NavWindowingHighlight);
		FastJSonReadImColor(ImGuiCol_NavWindowingDimBg);
		FastJSonReadImColor(ImGuiCol_ModalWindowDimBg);
		FastJSonReadImColorAlt(log_color_default);
		FastJSonReadImColorAlt(log_color_error);
		FastJSonReadImColorAlt(log_color_warning);
		FastJSonReadImColorAlt(log_color_debug);


		if (JSONData["Theme"].contains("ActiveAlpha"))
		{
			TransparentDefault = JSONData["Theme"]["ActiveAlpha"];
		}

		if (JSONData["Theme"].contains("InactiveAlpha"))
		{
			TransparentUnfocused = JSONData["Theme"]["InactiveAlpha"];
		}

		if (JSONData["Theme"].contains("Font"))
		{
			ImCurrentFont = JSONData["Theme"]["Font"];
		}
		
		if (JSONData["Theme"].contains("CellPadding"))
		{
			style.CellPadding.x = JSONData["Theme"]["CellPadding"][0];
			style.CellPadding.y = JSONData["Theme"]["CellPadding"][1];
		}

		IsLoaded = true;
	}
}

void CUIThemeManager::Load()
{
	json JSONData = {};
	string_path jfn;
	FS.update_path(jfn, "$app_data_root$", EFS.ChangeFileExt("editor_theme", ".json").c_str());

	if (std::filesystem::exists(jfn))
	{
		std::ifstream f(jfn);
		f >> JSONData;
	}

	if (!JSONData.contains("Theme"))
	{
		return;
	}

	ImGuiStyle& style = ImGui::GetStyle();
	ImVec4* colors = style.Colors;

	FastJSonReadImColor(ImGuiCol_WindowBg);
	FastJSonReadImColor(ImGuiCol_ChildBg);
	FastJSonReadImColor(ImGuiCol_PopupBg);
	FastJSonReadImColor(ImGuiCol_MenuBarBg);
	FastJSonReadImColor(ImGuiCol_Text);
	FastJSonReadImColor(ImGuiCol_TextDisabled);
	FastJSonReadImColor(ImGuiCol_TextSelectedBg);
	FastJSonReadImColor(ImGuiCol_TextLink);
	FastJSonReadImColor(ImGuiCol_FrameBg);
	FastJSonReadImColor(ImGuiCol_FrameBgHovered);
	FastJSonReadImColor(ImGuiCol_FrameBgActive);
	FastJSonReadImColor(ImGuiCol_Border);
	FastJSonReadImColor(ImGuiCol_BorderShadow);
	FastJSonReadImColor(ImGuiCol_TitleBg);
	FastJSonReadImColor(ImGuiCol_TitleBgActive);
	FastJSonReadImColor(ImGuiCol_TitleBgCollapsed);
	FastJSonReadImColor(ImGuiCol_ScrollbarBg);
	FastJSonReadImColor(ImGuiCol_ScrollbarGrab);
	FastJSonReadImColor(ImGuiCol_ScrollbarGrabHovered);
	FastJSonReadImColor(ImGuiCol_ScrollbarGrabActive);
	FastJSonReadImColor(ImGuiCol_SliderGrab);
	FastJSonReadImColor(ImGuiCol_SliderGrabActive);
	FastJSonReadImColor(ImGuiCol_CheckMark);
	FastJSonReadImColor(ImGuiCol_Button);
	FastJSonReadImColor(ImGuiCol_ButtonHovered);
	FastJSonReadImColor(ImGuiCol_ButtonActive);
	FastJSonReadImColor(ImGuiCol_Header);
	FastJSonReadImColor(ImGuiCol_HeaderHovered);
	FastJSonReadImColor(ImGuiCol_HeaderActive);
	FastJSonReadImColor(ImGuiCol_Separator);
	FastJSonReadImColor(ImGuiCol_SeparatorHovered);
	FastJSonReadImColor(ImGuiCol_SeparatorActive);
	FastJSonReadImColor(ImGuiCol_ResizeGrip);
	FastJSonReadImColor(ImGuiCol_ResizeGripHovered);
	FastJSonReadImColor(ImGuiCol_ResizeGripActive);
	FastJSonReadImColor(ImGuiCol_InputTextCursor);
	FastJSonReadImColor(ImGuiCol_Tab);
	FastJSonReadImColor(ImGuiCol_TabHovered);
	FastJSonReadImColor(ImGuiCol_TabActive);
	FastJSonReadImColor(ImGuiCol_TabUnfocused);
	FastJSonReadImColor(ImGuiCol_TabUnfocusedActive);
	FastJSonReadImColor(ImGuiCol_TabSelected);
	FastJSonReadImColor(ImGuiCol_TabSelectedOverline);
	FastJSonReadImColor(ImGuiCol_TabDimmed);
	FastJSonReadImColor(ImGuiCol_TabDimmedSelected);
	FastJSonReadImColor(ImGuiCol_TabDimmedSelectedOverline);
	FastJSonReadImColor(ImGuiCol_DockingPreview);
	FastJSonReadImColor(ImGuiCol_DockingEmptyBg);
	FastJSonReadImColor(ImGuiCol_TableHeaderBg);
	FastJSonReadImColor(ImGuiCol_TableBorderStrong);
	FastJSonReadImColor(ImGuiCol_TableBorderLight);
	FastJSonReadImColor(ImGuiCol_TableRowBg);
	FastJSonReadImColor(ImGuiCol_TableRowBgAlt);
	FastJSonReadImColor(ImGuiCol_PlotLines);
	FastJSonReadImColor(ImGuiCol_PlotLinesHovered);
	FastJSonReadImColor(ImGuiCol_PlotHistogram);
	FastJSonReadImColor(ImGuiCol_PlotHistogramHovered);
	FastJSonReadImColor(ImGuiCol_TreeLines);
	FastJSonReadImColor(ImGuiCol_DragDropTarget);
	FastJSonReadImColor(ImGuiCol_NavCursor);
	FastJSonReadImColor(ImGuiCol_NavWindowingHighlight);
	FastJSonReadImColor(ImGuiCol_NavWindowingDimBg);
	FastJSonReadImColor(ImGuiCol_ModalWindowDimBg);
	FastJSonReadImColorAlt(log_color_default);
	FastJSonReadImColorAlt(log_color_error);
	FastJSonReadImColorAlt(log_color_warning);
	FastJSonReadImColorAlt(log_color_debug);

	if (JSONData["Theme"].contains("ActiveAlpha"))
	{
		TransparentDefault = JSONData["Theme"]["ActiveAlpha"];
	}

	if (JSONData["Theme"].contains("InactiveAlpha"))
	{
		TransparentUnfocused = JSONData["Theme"]["InactiveAlpha"];
	}

	if (JSONData["Theme"].contains("Font"))
	{
		ImCurrentFont = JSONData["Theme"]["Font"];
	}

	if (JSONData["Theme"].contains("CellPadding"))
	{
		style.CellPadding.x = JSONData["Theme"]["CellPadding"][0];
		style.CellPadding.y = JSONData["Theme"]["CellPadding"][1];
	}

	IsLoaded = true;
}

#undef FastJSonReadImColor
#undef FastJSonWriteImColor