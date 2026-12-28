#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include "libslic3r/AppConfig.hpp"
#include "libslic3r/Model.hpp"
#include "libslic3r/Utils.hpp"
#include "slic3r/GUI/FullSpectrumDialog.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/OG_CustomCtrl.hpp"
#include "slic3r/GUI/Preferences.hpp"
#include "slic3r/GUI/Search.hpp"
#include "slic3r/GUI/Widgets/ComboBox.hpp"
#include "slic3r/GUI/Widgets/SpinInput.hpp"
#include "slic3r/GUI/Widgets/VirtualExtruderListBox.hpp"

#include <boost/filesystem.hpp>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <vector>
#include <wx/debug.h>
#include <wx/dialog.h>
#include <wx/frame.h>
#include <wx/spinctrl.h>

using namespace Slic3r;

int main(int argc, char **argv)
{
    auto has_display = [](const char *name) {
        const char *value = std::getenv(name);
        return value && *value;
    };
    if (!has_display("DISPLAY") && !has_display("WAYLAND_DISPLAY") &&
        !has_display("BROADWAY_DISPLAY")) {
        std::cerr << "GUI tests need a display. Run them with xvfb-run -a.\n";
        return 77;
    }

    namespace fs = boost::filesystem;
    const fs::path dir = fs::temp_directory_path() / fs::unique_path();
    if (!fs::create_directory(dir))
        return 1;
    ScopeGuard cleanup([&dir] {
        boost::system::error_code ec;
        fs::remove_all(dir, ec);
    });
    set_data_dir(dir.string());
    set_resources_dir(TEST_RESOURCES_DIR);
    set_var_dir(TEST_RESOURCES_DIR "/icons");
    set_local_dir(TEST_RESOURCES_DIR "/localization");

    // Initialize wxWidgets without starting the main window or background services.
    wxApp::SetInstance(new GUI::GUI_App(GUI::GUI_App::EAppMode::GCodeViewer));
    wxInitializer wx;
    if (!wx.IsOk())
        return 1;
    GUI::wxGetApp().init_fonts();
    GUI::wxGetApp().init_ui_colours();

    // Report wxWidgets assertions in the active test instead of waiting for a modal dialog.
    auto previous = wxSetAssertHandler([](const wxString &file, int line, const wxString &,
                                          const wxString &condition, const wxString &message) {
        FAIL_CHECK(file.ToStdString() << ':' << line << " " << condition.ToStdString()
                                       << " " << message.ToStdString());
    });
    ScopeGuard restore([previous] { wxSetAssertHandler(previous); });
    return Catch::Session().run(argc, argv);
}

static bool scroll(wxWindow &field, int direction)
{
    wxMouseEvent event(wxEVT_MOUSEWHEEL);
    event.SetEventObject(&field);
    event.m_wheelDelta = 120; // One wheel notch in wxWidgets.
    event.m_wheelRotation = direction * event.m_wheelDelta;
    return field.ProcessWindowEvent(event);
}

static void press(wxWindow &field, int key)
{
    wxKeyEvent event(wxEVT_KEY_DOWN);
    event.SetEventObject(&field);
    event.m_keyCode = key;
    field.ProcessWindowEvent(event);
}

TEST_CASE("Scrolling over a number leaves the value and text unchanged", "[SpinInput]")
{
    wxFrame parent(nullptr, wxID_ANY, "");
    const wxSize size(200, wxDefaultCoord);
    int changes = 0;
    auto check_input = [&changes](auto &input, auto value, int key, auto expected) {
        input.Bind(wxEVT_SPINCTRL, [&](wxCommandEvent &) { ++changes; });
        const wxString text = input.GetTextValue();
        REQUIRE_FALSE(text.empty());
        for (int direction : {-1, 1}) {
            CHECK_FALSE(scroll(input, direction));
            CHECK(input.GetValue() == value);
            CHECK(input.GetTextValue() == text);
            CHECK(changes == 0);
        }
        press(*input.GetText(), key);
        CHECK(input.GetValue() == expected);
        CHECK(changes > 0);
    };

    SECTION("Integer input")
    {
        SpinInput input(&parent, "15", "", wxDefaultPosition, size);
        check_input(input, 15, WXK_UP, 16);
    }

    SECTION("Decimal input")
    {
        SpinInputDouble input(&parent, "", "", wxDefaultPosition, size);
        input.SetValue(0.5);
        input.SetIncrement(0.25);
        check_input(input, 0.5, WXK_DOWN, 0.25);
    }
}

TEST_CASE("A list passes the wheel to the page only while closed", "[ComboBox]")
{
    wxFrame parent(nullptr, wxID_ANY, "");
    int changes = 0;
    ComboBox list(&parent, wxID_ANY);
    list.Append("First");
    list.Append("Second");
    list.Append("Third");
    list.SetSelection(1);
    list.Bind(wxEVT_COMBOBOX, [&](wxCommandEvent &) { ++changes; });

    for (int direction : {-1, 1}) {
        CHECK_FALSE(scroll(list, direction));
        CHECK(list.GetValue() == "Second");
        CHECK(changes == 0);
    }
    // Give GTK the final client size before the popup asks for screen coordinates.
    parent.SetClientSize(list.GetBestSize());
    parent.ShowWithoutActivating();
    press(list, WXK_RETURN);
    REQUIRE(list.GetDropDown().IsShown());
    CHECK(scroll(list, 1));
    CHECK(list.GetValue() == "Second");
    CHECK(changes == 0);
    list.GetDropDown().CallDismissAndNotify();
    CHECK_FALSE(scroll(list, -1));
    press(list, WXK_DOWN);
    CHECK(list.GetValue() == "Third");
    CHECK(changes == 1);
}

template<class T>
static T *find_control(wxWindow &window, bool (*matches)(const T &) = nullptr)
{
    for (wxWindow *child : window.GetChildren()) {
        if (auto *control = dynamic_cast<T *>(child); control && (!matches || matches(*control)))
            return control;
        if (auto *found = find_control<T>(*child, matches))
            return found;
    }
    return nullptr;
}

TEST_CASE("Clicking a loaded gradient selects it in the color mixer", "[FullSpectrum]")
{
    DynamicPrintConfig config;
    config.set_deserialize_strict("nozzle_diameter", "0.4,0.4");
    FullSpectrum::VirtualExtruderGradient gradient;
    gradient.stops = {{1, 0.25}, {2, 0.75}};
    Model model;
    // The virtual extruder follows the two physical extruders.
    model.virtual_extruders.push_back({3, std::nullopt, {}, gradient});
    GUI::FullSpectrumDialog dialog(nullptr, model, config);
    auto *list = find_control<GUI::VirtualExtruderListBox>(dialog);
    REQUIRE(list != nullptr);
    auto click = [list](const wxPoint &point) {
        wxMouseEvent event(wxEVT_LEFT_DOWN);
        event.SetEventObject(list);
        event.SetPosition(point);
        REQUIRE(list->ProcessWindowEvent(event));
    };
    const wxPoint row(list->GetClientSize().x / 2, list->ItemHeight() / 2);
    click(row);
    REQUIRE(list->GetMySelection() == 0);

    SECTION("The wheel cannot move a color stop")
    {
        auto *position = find_control<wxSpinCtrlDouble>(dialog);
        REQUIRE(position != nullptr);
        REQUIRE(position->GetValue() == 0.25);
        for (int direction : {-1, 1}) {
            CHECK(scroll(*position, direction));
            CHECK(position->GetValue() == 0.25);
            CHECK(dialog.result_virtual_extruders() == model.virtual_extruders);
        }
    }

    SECTION("A second click clears the selection without removing the gradient")
    {
        click(row);
        CHECK(list->GetMySelection() == wxNOT_FOUND);
        CHECK(dialog.result_virtual_extruders() == model.virtual_extruders);
        CHECK(dialog.removed_ids().empty());
    }

    SECTION("Clicking the trash icon removes the selected gradient")
    {
        const wxRect trash = list->TrashIconRect(0);
        click(trash.GetPosition() + trash.GetSize() / 2);
        CHECK(list->GetMySelection() == wxNOT_FOUND);
        CHECK(dialog.result_virtual_extruders().empty());
        CHECK(dialog.removed_ids() == std::vector<unsigned int>{3});
    }
}

TEST_CASE("Closing a nested dialog keeps the parent modal until it closes", "[Dialogs]")
{
    auto &app = GUI::wxGetApp();
    wxDialog outer(nullptr, wxID_ANY, "Parent");
    CHECK_FALSE(app.is_modal_dialog_open());
    outer.CallAfter([&] {
        CHECK(app.is_modal_dialog_open());
        wxDialog inner(&outer, wxID_ANY, "Confirmation");
        inner.CallAfter([&] {
            CHECK(app.is_modal_dialog_open());
            inner.EndModal(wxID_CANCEL);
        });
        CHECK(inner.ShowModal() == wxID_CANCEL);
        CHECK(app.is_modal_dialog_open());
        outer.EndModal(wxID_OK);
    });
    CHECK(outer.ShowModal() == wxID_OK);
    CHECK_FALSE(app.is_modal_dialog_open());
}

TEST_CASE("Cancelling preferences restores the saved graphics card", "[Preferences]")
{
    auto &app = GUI::wxGetApp();
    Search::OptionsSearcher searcher;
    app.set_searcher(&searcher);
    ScopeGuard reset([&app] {
        app.set_searcher(nullptr);
        app.app_config->reset();
    });
    app.app_config->set("graphics_card", "integrated");
    GUI::PreferencesDialog dialog(nullptr);
    auto *list = find_control<ComboBox>(dialog, [](const ComboBox &choice) {
        return choice.FindString("NVIDIA") != wxNOT_FOUND;
    });
    if (!boost::filesystem::exists("/proc/driver/nvidia/version")) {
        CHECK(list == nullptr);
        return;
    }

    REQUIRE(list != nullptr);
    REQUIRE(list->GetValue() == GUI::I18N::translate("Integrated"));
    wxString selection;
    std::string pending;
    dialog.CallAfter([&] {
        press(*list, WXK_UP);
        selection = list->GetValue();
        pending = app.app_config->get("graphics_card");
        wxCommandEvent cancel(wxEVT_BUTTON, wxID_CANCEL);
        dialog.ProcessWindowEvent(cancel);
    });
    dialog.show("", "Graphics");
    CHECK(selection == "NVIDIA");
    CHECK(pending == "integrated");
    CHECK(dialog.GetReturnCode() == wxID_CANCEL);
    CHECK(list->GetValue() == GUI::I18N::translate("Integrated"));
    CHECK(app.app_config->get("graphics_card") == "integrated");
}

TEST_CASE("Cancelling graphics preferences restores smoothing settings", "[Preferences]")
{
    auto &app = GUI::wxGetApp();
    Search::OptionsSearcher searcher;
    app.set_searcher(&searcher);
    ScopeGuard reset([&app] {
        app.set_searcher(nullptr);
        app.app_config->reset();
    });

    GUI::PreferencesDialog dialog(nullptr);
    auto *graphics = find_control<GUI::OG_CustomCtrl>(dialog, [](const auto &group) {
        return group.opt_group->get_field("smooth_gcode_layers") != nullptr;
    });
    REQUIRE(graphics != nullptr);
    auto *samples = graphics->opt_group->get_field("opengl_samples");
    REQUIRE(samples != nullptr);
    auto *list = dynamic_cast<ComboBox *>(samples->getWindow());
    REQUIRE(list != nullptr);
    auto *layers = graphics->opt_group->get_field("smooth_gcode_layers")->getWindow();
    REQUIRE(list->GetValue() == "4x");
    REQUIRE(GUI::CheckBox::GetValue(layers));

    dialog.CallAfter([&] {
        CHECK(graphics->IsShownOnScreen());
        press(*list, WXK_DOWN);
        CHECK(list->GetValue() == "8x");
        GUI::CheckBox::SetValue(layers, false);
        wxCommandEvent toggle(wxEVT_CHECKBOX, layers->GetId());
        toggle.SetEventObject(layers);
        layers->ProcessWindowEvent(toggle);
        CHECK_FALSE(GUI::CheckBox::GetValue(layers));
        wxCommandEvent cancel(wxEVT_BUTTON, wxID_CANCEL);
        dialog.ProcessWindowEvent(cancel);
    });
    dialog.show("", "Graphics");
    CHECK(list->GetValue() == "4x");
    CHECK(GUI::CheckBox::GetValue(layers));
    CHECK(app.app_config->get("opengl_samples") == "4");
    CHECK(app.app_config->get_bool("smooth_gcode_layers"));
}

TEST_CASE("Switching languages updates both the main and fork translations", "[I18N]")
{
    auto &app = GUI::wxGetApp();
    app.app_config->set("translation_language", "ru_RU");
    REQUIRE(app.load_language("", true));
    CHECK(GUI::I18N::translate_utf8("Cancel") == "Отмена");
    CHECK(GUI::I18N::translate_utf8("Graphics card") == "Видеокарта");
    CHECK(GUI::I18N::translate_utf8("Graphics") == "Графика");

    REQUIRE(app.load_language("en_US", false));
    CHECK(GUI::I18N::translate_utf8("Cancel") == "Cancel");
    CHECK(GUI::I18N::translate_utf8("Graphics card") == "Graphics card");
}
