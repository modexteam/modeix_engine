#pragma once

#include <filesystem>
#include <string>
#include <system_error>

namespace ModeIX
{
// Both paths are normalized physical paths. Reject sibling roots and escape paths.
inline std::filesystem::path SdkOutputRelativePath(const std::filesystem::path& gameData,
    const std::filesystem::path& writtenFile)
{
    const auto relative = writtenFile.lexically_relative(gameData);
    if (relative.empty() || relative.is_absolute() || relative == "." || *relative.begin() == "..")
        return {};

    for (const auto& component : relative)
        if (component == "temp" || component == "logs" || component == "savedgames" || component == "screenshots")
            return {};

    const auto name = relative.filename().string();
    const auto extension = relative.extension();
    if (name.compare(0, 6, "build.") == 0 || name == "recalculation_data_slots.details" ||
        extension == ".temp" || extension == ".tmp" || extension == ".log" || extension == ".err")
        return {};

    return relative;
}

inline bool CopySdkBuildOutput(const std::filesystem::path& source,
    const std::filesystem::path& output,
    const std::filesystem::path& relative,
    std::error_code& error)
{
    const auto destination = output / "gamedata" / relative;
    std::filesystem::create_directories(destination.parent_path(), error);
    if (error) return false;
    return std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing, error);
}
}
