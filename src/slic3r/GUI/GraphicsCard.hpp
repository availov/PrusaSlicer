///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#ifndef slic3r_GUI_GraphicsCard_hpp_
#define slic3r_GUI_GraphicsCard_hpp_

namespace Slic3r {

class AppConfig;

namespace GUI {

// Returns true if the driver of the NVIDIA card is loaded. Without it there is no card to choose.
bool is_nvidia_card_available();

// Selects the card which draws the 3D scene, as set by "graphics_card" in the application settings.
// OpenGL reads the choice only once, so call it before the first window is created.
void select_graphics_card(const AppConfig &app_config);

} // namespace GUI
} // namespace Slic3r

#endif // slic3r_GUI_GraphicsCard_hpp_
