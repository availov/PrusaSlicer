#include <catch2/catch_test_macros.hpp>

#include "libslic3r/AppConfig.hpp"
#include "libslic3r/Thread.hpp"
#include "libslic3r/Utils.hpp"

#include <boost/filesystem.hpp>

using namespace Slic3r;

TEST_CASE("Application updates use this fork unless a custom URL is configured", "[AppConfig]")
{
    AppConfig config(AppConfig::EAppMode::Editor);
    const std::string url =
        "https://raw.githubusercontent.com/availov/PrusaSlicer/main/PrusaSlicer.version";
    CHECK(config.version_check_url() == url);

    config.set("version_check_url", "https://example.org/PrusaSlicer.version");
    CHECK(config.version_check_url() == "https://example.org/PrusaSlicer.version");

    config.set("version_check_url", "");
    CHECK(config.version_check_url() == url);
}

#ifdef __linux__
TEST_CASE("The editor and viewer remember separate graphics cards", "[AppConfig][GraphicsCard]")
{
    namespace fs = boost::filesystem;
    const fs::path dir = fs::temp_directory_path() / fs::unique_path();
    REQUIRE(fs::create_directory(dir));
    ScopeGuard cleanup([dir, previous = data_dir()] {
        set_data_dir(previous);
        boost::system::error_code ec;
        fs::remove_all(dir, ec);
    });
    set_data_dir(dir.string());
    save_main_thread_id();

    AppConfig editor(AppConfig::EAppMode::Editor);
    AppConfig viewer(AppConfig::EAppMode::GCodeViewer);
    CHECK(editor.get("graphics_card") == "nvidia");
    CHECK(viewer.get("graphics_card") == "nvidia");

    editor.set("graphics_card", "integrated");
    editor.save();
    viewer.save();
    REQUIRE(editor.exists());
    REQUIRE(viewer.exists());

    editor.reset();
    viewer.set("graphics_card", "integrated");
    REQUIRE(editor.load().empty());
    REQUIRE(viewer.load().empty());
    CHECK(editor.get("graphics_card") == "integrated");
    CHECK(viewer.get("graphics_card") == "nvidia");
}
#endif
