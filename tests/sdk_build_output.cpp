#include "../src/xrCore/SdkBuildOutput.h"
#include <cassert>
#include <fstream>

int main(int argc, char** argv)
{
    assert(argc == 2);
    namespace fs = std::filesystem;
    const fs::path root = fs::path(argv[1]);
    const auto game = root / "Separate Game" / "gamedata";
    const auto output = root / "SDK" / "output";
    const auto level = game / "levels" / "test";
    const auto source = level / "level.spawn";
    const auto relative = ModeIX::SdkOutputRelativePath(game, source);
    assert(relative == fs::path("levels/test/level.spawn"));
    assert(ModeIX::SdkOutputRelativePath(game, level / "lmap#1_1.dds") == fs::path("levels/test/lmap#1_1.dds"));
    assert(ModeIX::SdkOutputRelativePath(game, level / "build.prj").empty());
    assert(ModeIX::SdkOutputRelativePath(game, level / "level.ai.temp").empty());
    assert(ModeIX::SdkOutputRelativePath(game, game.parent_path() / "gamedata_other" / "test.spawn").empty());
    fs::create_directories(level);
    std::ofstream(level / "untouched.ltx") << "Not generated";
    std::error_code error;
    for (int i = 1; i <= 2; ++i)
    {
        std::ofstream(source) << i;
        assert(ModeIX::CopySdkBuildOutput(source, output, relative, error) && !error);
        int value = 0;
        std::ifstream(output / "gamedata" / relative) >> value;
        assert(value == i);
    }
    assert(!fs::exists(output / "gamedata" / "levels" / "test" / "untouched.ltx"));
}
