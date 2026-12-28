///|/ Copyright (c) Prusa Research 2018 Vojtěch Bubník @bubnikv
///|/
///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#include "I18N.hpp"

#ifdef __WXGTK3__
#include <gtk/gtk.h>
#endif

namespace Slic3r { namespace GUI { 

#ifdef __WXGTK3__
static gchar* translate_standard_button(const gchar *label, gpointer)
{
    // The access key is marked with "_" in GTK and with "&" in the dictionary, where some of the
    // texts have no access key at all.
    wxString text = wxString::FromUTF8(label);
    wxString text_without_key = text;
    text.Replace("_", "&");
    text_without_key.Replace("_", "");
    const wxString *translation = wxTranslations::Get()->GetTranslatedString(text);
    if (translation == nullptr)
        translation = wxTranslations::Get()->GetTranslatedString(text_without_key);
    if (translation == nullptr)
        return const_cast<gchar*>(g_dpgettext2("gtk30", "Stock label", label));

    text = *translation;
    text.Replace("&", "_");
    // GTK does not copy the text, so it must never be released.
    return const_cast<gchar*>(g_intern_string(text.utf8_str()));
}

// GTK does not use the standard buttons in its message boxes, it creates similar ones.
static gboolean translate_message_box(GSignalInvocationHint*, guint, const GValue *param_values,
    gpointer)
{
    gpointer widget = g_value_peek_pointer(param_values);
    if (!GTK_IS_MESSAGE_DIALOG(widget))
        return TRUE;

    static const std::pair<int, const char*> buttons[] = {
        { GTK_RESPONSE_OK, "_OK" }, { GTK_RESPONSE_CANCEL, "_Cancel" },
        { GTK_RESPONSE_YES, "_Yes" }, { GTK_RESPONSE_NO, "_No" },
    };
    for (const auto &[response, label] : buttons) {
        GtkWidget *button = gtk_dialog_get_widget_for_response(GTK_DIALOG(widget), response);
        // Buttons with a text set by the application are already translated.
        if (button != nullptr
            && g_strcmp0(gtk_button_get_label(GTK_BUTTON(button)), g_dgettext("gtk30", label)) == 0)
            gtk_button_set_label(GTK_BUTTON(button), translate_standard_button(label, nullptr));
    }
    return TRUE;
}

void I18N::translate_standard_buttons()
{
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    // GTK creates the table of translation functions on the first lookup.
    GtkStockItem item;
    gtk_stock_lookup("gtk-cancel", &item);
    gtk_stock_set_translate_func("gtk30", translate_standard_button, nullptr, nullptr);
    G_GNUC_END_IGNORE_DEPRECATIONS

    // The signal belongs to a class which is not loaded until the first widget is created.
    g_type_class_unref(g_type_class_ref(GTK_TYPE_WIDGET));
    g_signal_add_emission_hook(g_signal_lookup("realize", GTK_TYPE_WIDGET), 0,
        translate_message_box, nullptr, nullptr);
}
#endif

wxString L_str(const std::string &str)
{
	//! Explicitly specify that the source string is already in UTF-8 encoding
	return wxGetTranslation(wxString(str.c_str(), wxConvUTF8));
}

} }
