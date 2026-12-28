///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "GraphicsCard.hpp"

#include <cstdlib>

#include <boost/filesystem/operations.hpp>

#include "libslic3r/AppConfig.hpp"

namespace Slic3r {
namespace GUI {

bool is_nvidia_card_available()
{
    // The file exists only while the driver is loaded.
    return boost::filesystem::exists("/proc/driver/nvidia/version");
}

void select_graphics_card(const AppConfig &app_config)
{
    // The integrated card is used by default. The variables are inherited when the application is
    // started from its own window, so they have to be removed.
    if (app_config.get("graphics_card") == "integrated") {
        ::unsetenv("__NV_PRIME_RENDER_OFFLOAD");
        ::unsetenv("__GLX_VENDOR_LIBRARY_NAME");
        return;
    }
    // Without the driver these variables would leave the application without OpenGL.
    if (!is_nvidia_card_available())
        return;
    // Variables that are already set are kept. If the application does not start on the NVIDIA
    // card, it can be launched with __GLX_VENDOR_LIBRARY_NAME=mesa.
    ::setenv("__NV_PRIME_RENDER_OFFLOAD", "1", /* replace */ false);
    ::setenv("__GLX_VENDOR_LIBRARY_NAME", "nvidia", /* replace */ false);
}

} // namespace GUI
} // namespace Slic3r
