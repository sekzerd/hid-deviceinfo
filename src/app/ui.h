#ifndef UI_H
#define UI_H

#include <ktui/ktui.hpp>

class App;

namespace ui {

// Builds the whole window content from the current state. Called again every
// time the device list, the language or the theme changes.
ktui::WidgetPtr build(App& app);

} // namespace ui

#endif // UI_H
