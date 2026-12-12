// Persisted user settings, stored as an INI file below %LOCALAPPDATA%.
//
// The file keeps the keys the Qt build used (vid, pid, write_buffer, dark_mode,
// language) so an existing configuration keeps working, and it still falls back
// to the old ~/sino_timesync.ini. The Qt build's read_buffer key is ignored: the
// receive log is session data now.
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <string>

struct AppConfig {
    std::string vid{"0x258A"};
    std::string pid{"0x0138"};
    std::string write_buffer;
    bool dark_mode{false};
    std::string language{"en"};

    void load();
    void save() const;

    [[nodiscard]] bool chinese() const noexcept {
        return language.rfind("zh", 0) == 0;
    }
};

// %LOCALAPPDATA%\hid-deviceinfo\config.ini
std::string config_file_path();

// Follows the Windows "app mode" (Settings > Personalisation > Colours).
bool system_prefers_dark();

#endif // APP_CONFIG_H
