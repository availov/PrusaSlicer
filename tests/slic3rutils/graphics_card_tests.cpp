#include <catch2/catch_test_macros.hpp>

#include "libslic3r/AppConfig.hpp"
#include "libslic3r/Utils.hpp"
#include "slic3r/GUI/GraphicsCard.hpp"

#include <boost/filesystem.hpp>
#include <cstdlib>
#include <optional>

using namespace Slic3r;

static std::optional<std::string> variable(const char *name)
{
    if (const char *value = std::getenv(name))
        return value;
    return std::nullopt;
}

static ScopeGuard preserve_variable(const char *name)
{
    return ScopeGuard([name, saved = variable(name)] {
        if (saved)
            ::setenv(name, saved->c_str(), 1);
        else
            ::unsetenv(name);
    });
}

TEST_CASE("Graphics card selection respects the driver and launch environment", "[GraphicsCard]")
{
    constexpr auto offload = "__NV_PRIME_RENDER_OFFLOAD";
    constexpr auto vendor = "__GLX_VENDOR_LIBRARY_NAME";
    auto restore_offload = preserve_variable(offload);
    auto restore_vendor = preserve_variable(vendor);
    AppConfig config(AppConfig::EAppMode::Editor);

    SECTION("The integrated card clears NVIDIA settings inherited from the parent")
    {
        REQUIRE(::setenv(offload, "1", 1) == 0);
        REQUIRE(::setenv(vendor, "nvidia", 1) == 0);
        config.set("graphics_card", "integrated");
        GUI::select_graphics_card(config);
        CHECK_FALSE(variable(offload));
        CHECK_FALSE(variable(vendor));
    }

    SECTION("Explicit OpenGL overrides survive the default selection")
    {
        REQUIRE(::setenv(offload, "0", 1) == 0);
        REQUIRE(::setenv(vendor, "mesa", 1) == 0);
        GUI::select_graphics_card(config);
        CHECK(variable(offload) == "0");
        CHECK(variable(vendor) == "mesa");
    }

    SECTION("A clean launch enables NVIDIA only when its driver is loaded")
    {
        REQUIRE(::unsetenv(offload) == 0);
        REQUIRE(::unsetenv(vendor) == 0);
        GUI::select_graphics_card(config);
        if (boost::filesystem::exists("/proc/driver/nvidia/version")) {
            CHECK(variable(offload) == "1");
            CHECK(variable(vendor) == "nvidia");
        } else {
            CHECK_FALSE(variable(offload));
            CHECK_FALSE(variable(vendor));
        }
    }
}
