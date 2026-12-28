///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#ifndef slic3r_GUI_MenuTitleBarFrame_hpp_
#define slic3r_GUI_MenuTitleBarFrame_hpp_

#include "GUI_Utils.hpp"

namespace Slic3r {
namespace GUI {

#ifdef __WXGTK3__

// Shows a window whose menu bar takes the place of the title: the menus and the window buttons
// share one row, and the title text is visible only in the task bar and the window switcher.
class MenuTitleBarFrame : public DPIFrame
{
public:
    MenuTitleBarFrame(wxWindow *parent, wxWindowID id, const wxString &title, const wxPoint &pos,
        const wxSize &size, long style, const wxString &name, int font_point_size);

    void GTKHandleRealized() override;
    void on_fullscreen_changed(bool is_fullscreen);

protected:
    void AttachMenuBar(wxMenuBar *menu_bar) override;
    void DetachMenuBar() override;

    void DoGetPosition(int *x, int *y) const override;
    void DoGetSize(int *width, int *height) const override;
    void DoGetClientSize(int *width, int *height) const override;

private:
    void move_menu_bar_to_title();
    void move_menu_bar_to_content();
    bool is_menu_bar_in_title() const;

    GtkWidget *m_title_bar;
};

#else

using MenuTitleBarFrame = DPIFrame;

#endif // __WXGTK3__

} // namespace GUI
} // namespace Slic3r

#endif // slic3r_GUI_MenuTitleBarFrame_hpp_
