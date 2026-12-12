#ifndef UI_H
#define UI_H

#include <ktui/ktui.hpp>

#include <memory>
#include <string>

class App;

namespace ui {

// Design tokens from the KerneTile design document (Untitled.fig, "Colour"
// board): the same palette in light and dark, applied to the whole theme so
// stock controls (combo box, text fields, scroll bars) match the mockup.
ktui::Theme theme(bool dark);

// The application icon (IDI_APPICON in app.rc) decoded once, used by the page
// header and by the window title bar painter.
std::shared_ptr<ktui::ImageBuffer> app_icon();

// Builds the whole window content from the current state. Called again every
// time the device list, the language or the theme changes.
ktui::WidgetPtr build(App& app);

// Body of the update-check dialog: the version this build reports, the newest one
// published on GitHub, and the verdict (or the reason the check failed).
ktui::WidgetPtr update_dialog_content(App& app, const std::string& current,
                                      const std::string& latest, bool check_ok,
                                      const std::string& error);

} // namespace ui

#endif // UI_H
