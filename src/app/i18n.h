// UI strings.
//
// The text itself lives in resources/i18n/en.txt and resources/i18n/zh.txt,
// which the resource compiler embeds into the executable as RCDATA. This
// header only declares the shape; a missing key falls back to the English
// file, so a partially translated table still renders.
#ifndef I18N_H
#define I18N_H

#include <string>

namespace i18n {

struct Strings {
    std::string app_title;
    std::string app_subtitle;
    std::string status_connected;
    std::string status_disconnected;
    std::string status_idle;
    std::string refreshed_at;
    std::string language_name;
    std::string version_label;
    std::string reload;
    std::string find_device;
    std::string device_info;
    std::string device_path;
    std::string product;
    std::string manufacturer;
    std::string interface_number;
    std::string release;
    std::string version;
    std::string usage;
    std::string usage_page;
    std::string serial_number;
    std::string report_lengths;
    std::string data_transfer;
    std::string send;
    std::string send_hint;
    std::string send_placeholder;
    std::string receive;
    std::string auto_read;
    std::string read;
    std::string clear;
    std::string save;
    std::string exported_at;
    std::string text_files;
    std::string saved_to;
    std::string select_device;
    std::string language_button;
    std::string theme_light;
    std::string theme_dark;
    std::string no_device;
    std::string err_no_devices;
    std::string err_invalid_vid_pid;
    std::string err_no_device;
    std::string err_open_failed;
    std::string err_empty_hex;
    std::string err_write_failed;
    std::string err_read_failed;
    std::string check_update;
    std::string update_checking;
    std::string update_title;
    std::string current_version;
    std::string latest_version;
    std::string update_available;
    std::string update_is_latest;
    std::string update_failed;
    std::string open_release_page;
    std::string close_button;
    std::string err_save_failed;
    std::string err_nothing_to_save;
};

// `chinese` selects the zh table, anything else the English one. Both tables
// are parsed from the embedded resources on first use.
const Strings& get(bool chinese);

} // namespace i18n

#endif // I18N_H
