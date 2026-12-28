///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#ifndef slic3r_GUI_DetachedDialogs_hpp_
#define slic3r_GUI_DetachedDialogs_hpp_

namespace Slic3r {
namespace GUI {

// Lets the user move a dialog without moving the window it belongs to. Call it once, before
// the first dialog is shown.
void detach_dialogs_from_parent_windows();

} // namespace GUI
} // namespace Slic3r

#endif // slic3r_GUI_DetachedDialogs_hpp_
