///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "DetachedDialogs.hpp"

#include <gtk/gtk.h>

namespace Slic3r {
namespace GUI {

// GNOME glues a dialog to its parent window if the dialog is marked as modal for the window
// manager: dragging the dialog moves the parent and restores it if it was maximized. The mark is
// not needed to block the parent, GTK does not pass input to it while a modal dialog is open.
static void clear_modal_mark(GtkWidget *window)
{
    if (gtk_widget_get_realized(window))
        gdk_window_set_modal_hint(gtk_widget_get_window(window), FALSE);
}

static void on_modal_changed(GtkWidget *window, GParamSpec *, gpointer)
{
    clear_modal_mark(window);
}

static gboolean on_widget_realized(GSignalInvocationHint *, guint, const GValue *param_values,
    gpointer)
{
    gpointer widget = g_value_peek_pointer(param_values);
    if (GTK_IS_WINDOW(widget)) {
        clear_modal_mark(GTK_WIDGET(widget));
        // GTK sets the mark again each time an already created dialog is reopened.
        g_signal_handlers_disconnect_by_func(widget, (gpointer) on_modal_changed, nullptr);
        g_signal_connect(widget, "notify::modal", G_CALLBACK(on_modal_changed), nullptr);
    }
    return TRUE;
}

void detach_dialogs_from_parent_windows()
{
    // The signal belongs to a class which is not loaded until the first widget is created.
    g_type_class_unref(g_type_class_ref(GTK_TYPE_WIDGET));
    g_signal_add_emission_hook(g_signal_lookup("realize", GTK_TYPE_WIDGET), 0, on_widget_realized,
        nullptr, nullptr);
}

} // namespace GUI
} // namespace Slic3r
