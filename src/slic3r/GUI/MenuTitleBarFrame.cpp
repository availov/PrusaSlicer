///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "MenuTitleBarFrame.hpp"

#ifdef __WXGTK3__

#include <wx/menu.h>

#include <gtk/gtk.h>

namespace Slic3r {
namespace GUI {

static const char *TITLE_BAR_CLASS = "menu-title-bar";

// Makes the row as low as a usual menu bar. Without it the theme reserves about 47 pixels.
static const char *TITLE_BAR_CSS = R"(
    headerbar.menu-title-bar {
        min-height: 0;
        padding: 0 4px 0 0;
    }
    headerbar.menu-title-bar menubar {
        background: none;
        box-shadow: none;
    }
    headerbar.menu-title-bar menu separator {
        margin: 0;
    }
    headerbar.menu-title-bar button.titlebutton {
        margin-top: 0;
        margin-bottom: 0;
    }
)";

static GtkWidget *create_title_bar()
{
    GtkWidget *title_bar = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(title_bar), TRUE);
    // An empty widget instead of the title text.
    gtk_header_bar_set_custom_title(GTK_HEADER_BAR(title_bar),
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0));
    gtk_style_context_add_class(gtk_widget_get_style_context(title_bar), TITLE_BAR_CLASS);

    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider, TITLE_BAR_CSS, -1, nullptr);
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(title_bar),
        GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);

    gtk_widget_show(title_bar);
    return title_bar;
}

static gboolean on_window_state(GtkWidget *, GdkEventWindowState *event, MenuTitleBarFrame *frame)
{
    if ((event->changed_mask & GDK_WINDOW_STATE_FULLSCREEN) != 0)
        frame->on_fullscreen_changed((event->new_window_state & GDK_WINDOW_STATE_FULLSCREEN) != 0);
    return FALSE;
}

MenuTitleBarFrame::MenuTitleBarFrame(wxWindow *parent, wxWindowID id, const wxString &title,
    const wxPoint &pos, const wxSize &size, long style, const wxString &name, int font_point_size)
    : DPIFrame(parent, id, title, pos, size, style, name, font_point_size)
    , m_title_bar(create_title_bar())
{
    gtk_window_set_titlebar(GTK_WINDOW(m_widget), m_title_bar);
    // wxWidgets expects the same system title here as on the windows shown before. It would
    // subtract its height from the requested size and wait for its actual size before showing.
    m_decorSize = DecorSize();
    m_deferShow = false;
    g_signal_connect(m_widget, "window-state-event", G_CALLBACK(on_window_state), this);
}

void MenuTitleBarFrame::GTKHandleRealized()
{
    DPIFrame::GTKHandleRealized();
    // wxWidgets sets its own button layout with an icon on the left, return to the system one.
    gtk_header_bar_set_decoration_layout(GTK_HEADER_BAR(m_title_bar), nullptr);
}

void MenuTitleBarFrame::AttachMenuBar(wxMenuBar *menu_bar)
{
    DPIFrame::AttachMenuBar(menu_bar);
    if (menu_bar != nullptr && !IsFullScreen())
        move_menu_bar_to_title();
}

void MenuTitleBarFrame::DetachMenuBar()
{
    // wxFrame removes the menu bar from the place where it has put it.
    if (is_menu_bar_in_title())
        move_menu_bar_to_content();
    DPIFrame::DetachMenuBar();
}

// On X11 wxWidgets does not expect a window to draw its own title and counts the title and
// the shadow as a part of the window. Passing such a rectangle back to SetSize() would move and
// enlarge the window, so the position and the size are taken from GTK, which excludes them.
void MenuTitleBarFrame::DoGetPosition(int *x, int *y) const
{
    if (gtk_widget_get_mapped(m_widget))
        gtk_window_get_position(GTK_WINDOW(m_widget), x, y);
    else
        DPIFrame::DoGetPosition(x, y);
}

void MenuTitleBarFrame::DoGetSize(int *width, int *height) const
{
    // The cached client size is valid once GTK has applied the last requested size.
    if (m_useCachedClientSize)
        gtk_window_get_size(GTK_WINDOW(m_widget), width, height);
    else
        DPIFrame::DoGetSize(width, height);
}

void MenuTitleBarFrame::DoGetClientSize(int *width, int *height) const
{
    DPIFrame::DoGetClientSize(width, height);
    // Until GTK applies the requested size, wxFrame calculates the client height and subtracts
    // the menu bar, which does not take any space from the client area here.
    if (height != nullptr && !m_useCachedClientSize && !IsIconized() && is_menu_bar_in_title()) {
        int menu_bar_height = 0;
        gtk_widget_get_preferred_height(m_frameMenuBar->m_widget, nullptr, &menu_bar_height);
        *height += menu_bar_height;
    }
}

void MenuTitleBarFrame::move_menu_bar_to_title()
{
    GtkWidget *menu_bar = m_frameMenuBar->m_widget;
    g_object_ref(menu_bar);
    gtk_container_remove(GTK_CONTAINER(m_mainWidget), menu_bar);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(m_title_bar), menu_bar);
    g_object_unref(menu_bar);
}

void MenuTitleBarFrame::move_menu_bar_to_content()
{
    GtkWidget *menu_bar = m_frameMenuBar->m_widget;
    g_object_ref(menu_bar);
    gtk_container_remove(GTK_CONTAINER(m_title_bar), menu_bar);
    gtk_box_pack_start(GTK_BOX(m_mainWidget), menu_bar, FALSE, FALSE, 0);
    gtk_box_reorder_child(GTK_BOX(m_mainWidget), menu_bar, 0);
    g_object_unref(menu_bar);
}

bool MenuTitleBarFrame::is_menu_bar_in_title() const
{
    return m_frameMenuBar != nullptr
        && gtk_widget_get_parent(m_frameMenuBar->m_widget) == m_title_bar;
}

// GTK hides the title bar of a full screen window. The menu bar must stay visible there, otherwise
// its keyboard shortcuts stop working, including the one that leaves the full screen mode.
void MenuTitleBarFrame::on_fullscreen_changed(bool is_fullscreen)
{
    if (m_frameMenuBar == nullptr)
        return;
    if (is_fullscreen && is_menu_bar_in_title())
        move_menu_bar_to_content();
    else if (!is_fullscreen && !is_menu_bar_in_title())
        move_menu_bar_to_title();
}

} // namespace GUI
} // namespace Slic3r

#endif // __WXGTK3__
