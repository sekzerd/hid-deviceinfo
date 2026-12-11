#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

#include <cstdio>
#include <memory>
#include <string>

#include <ktui/ktui.hpp>

#include "app/app.h"
#include "app/app_config.h"
#include "hid/hidpp_bridge.h"

namespace {

void write_console(const std::string& utf8) {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out == nullptr || out == INVALID_HANDLE_VALUE || utf8.empty()) {
        return;
    }
    DWORD written = 0;
    WriteFile(out, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
}

std::string format_line(const char* pattern, unsigned a, unsigned b, int interface_number,
                   const std::string& product, const std::string& path) {
    char head[160];
    std::snprintf(head, sizeof(head), pattern, a, b, interface_number);
    std::string line(head);
    if (!product.empty()) {
        line += product;
        line += "  ";
    }
    line += path;
    line += "\n";
    return line;
}

// --dump-devices: list every HID collection hidpp can see and exit.
int dump_devices() {
    // The app is a GUI binary; borrow the console of the shell that started it.
    if (!AttachConsole(ATTACH_PARENT_PROCESS)) {
        return 0;
    }
    SetConsoleOutputCP(CP_UTF8);

    hidpp_bridge::Library library;
    std::string error;
    if (!library.refresh(&error)) {
        write_console("failed to enumerate HID devices: " + error + "\n");
        return 1;
    }

    const auto& collections = library.collections();
    write_console("found " + std::to_string(collections.size()) + " HID collection(s)\n");
    for (const hidpp_bridge::CollectionInfo& info : collections) {
        write_console(format_line("%04X:%04X  iface=%d  ", info.vendor_id, info.product_id,
                             info.interface_number, info.product, info.path));
    }

    FreeConsole();
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--dump-devices") {
            return dump_devices();
        }
    }

    ktui::Application app;

    ktui::WindowDesc desc;
    desc.title = "HID Device Info";
    desc.size = {900.0f, 780.0f};
    desc.min_size = {720.0f, 560.0f};

    auto window = app.create_window(desc);
    if (!window) {
        return 1;
    }
    window->titlebar().set_icon_text("");

    App state(app, window);
    state.start();

    window->on_close([&app, &state]() {
        state.shutdown();
        app.quit(0);
        return true;
    });

    window->show();

    const int result = app.run();
    state.shutdown();
    return result;
}
