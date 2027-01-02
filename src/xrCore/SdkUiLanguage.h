#pragma once

#include <fstream>

// SDK tools call this after the locator has initialized. Keeping the preference
// separate prevents a compiler closing later from overwriting an editor theme.
namespace ModeIX
{
inline int ReadSdkLanguage(int fallback = 0)
{
    string_path path;
    FS.update_path(path, "$app_data_root$", "sdk_language.txt");
    int language = 0;
    std::ifstream input(path);
    return input >> language && (language == 0 || language == 1) ? language : fallback;
}

inline void WriteSdkLanguage(int language)
{
    string_path path;
    FS.update_path(path, "$app_data_root$", "sdk_language.txt");
    std::ofstream output(path);
    output << (language == 1 ? 1 : 0) << '\n';
    if (!output) Msg("! Cannot save SDK language: %s", path);
}
}
