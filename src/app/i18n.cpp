#include "app/i18n.h"

#include <windows.h>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>

namespace i18n {
namespace {

constexpr int kEnglishResource = 201;
constexpr int kChineseResource = 202;

std::string trim(const std::string& text) {
    const auto is_space = [](char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    };
    std::size_t begin = 0;
    while (begin < text.size() && is_space(text[begin])) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin && is_space(text[end - 1])) {
        --end;
    }
    return text.substr(begin, end - begin);
}

std::string load_resource(int id) {
    // MAKEINTRESOURCEW(10) is RT_RCDATA in its wide form.
    const HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
    if (!resource) {
        return {};
    }
    const DWORD size = SizeofResource(nullptr, resource);
    const HGLOBAL handle = LoadResource(nullptr, resource);
    if (!handle || size == 0) {
        return {};
    }
    const void* data = LockResource(handle);
    if (!data) {
        return {};
    }
    return std::string(static_cast<const char*>(data), static_cast<std::size_t>(size));
}

using Table = std::unordered_map<std::string, std::string>;

Table parse(const std::string& text) {
    Table table;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos) {
            end = text.size();
        }
        const std::string line = trim(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        table[trim(line.substr(0, equals))] = trim(line.substr(equals + 1));
    }
    return table;
}

void apply(const Table& english, const Table& table, Strings* out) {
    const auto pick = [&](const char* key) {
        const auto it = table.find(key);
        if (it != table.end() && !it->second.empty()) {
            return it->second;
        }
        const auto fallback = english.find(key);
        return fallback != english.end() ? fallback->second : std::string(key);
    };

#define HID_I18N_FIELD(field) out->field = pick(#field)
    HID_I18N_FIELD(app_title);
    HID_I18N_FIELD(app_subtitle);
    HID_I18N_FIELD(status_connected);
    HID_I18N_FIELD(status_disconnected);
    HID_I18N_FIELD(status_idle);
    HID_I18N_FIELD(refreshed_at);
    HID_I18N_FIELD(language_name);
    HID_I18N_FIELD(version_label);
    HID_I18N_FIELD(reload);
    HID_I18N_FIELD(find_device);
    HID_I18N_FIELD(device_info);
    HID_I18N_FIELD(device_path);
    HID_I18N_FIELD(product);
    HID_I18N_FIELD(manufacturer);
    HID_I18N_FIELD(interface_number);
    HID_I18N_FIELD(release);
    HID_I18N_FIELD(version);
    HID_I18N_FIELD(usage);
    HID_I18N_FIELD(usage_page);
    HID_I18N_FIELD(serial_number);
    HID_I18N_FIELD(report_lengths);
    HID_I18N_FIELD(data_transfer);
    HID_I18N_FIELD(send);
    HID_I18N_FIELD(send_hint);
    HID_I18N_FIELD(send_placeholder);
    HID_I18N_FIELD(receive);
    HID_I18N_FIELD(auto_read);
    HID_I18N_FIELD(read);
    HID_I18N_FIELD(clear);
    HID_I18N_FIELD(save);
    HID_I18N_FIELD(exported_at);
    HID_I18N_FIELD(text_files);
    HID_I18N_FIELD(saved_to);
    HID_I18N_FIELD(select_device);
    HID_I18N_FIELD(language_button);
    HID_I18N_FIELD(theme_light);
    HID_I18N_FIELD(theme_dark);
    HID_I18N_FIELD(no_device);
    HID_I18N_FIELD(err_no_devices);
    HID_I18N_FIELD(err_invalid_vid_pid);
    HID_I18N_FIELD(err_no_device);
    HID_I18N_FIELD(err_open_failed);
    HID_I18N_FIELD(err_empty_hex);
    HID_I18N_FIELD(err_write_failed);
    HID_I18N_FIELD(err_read_failed);
    HID_I18N_FIELD(check_update);
    HID_I18N_FIELD(update_checking);
    HID_I18N_FIELD(update_title);
    HID_I18N_FIELD(current_version);
    HID_I18N_FIELD(latest_version);
    HID_I18N_FIELD(update_available);
    HID_I18N_FIELD(update_is_latest);
    HID_I18N_FIELD(update_failed);
    HID_I18N_FIELD(open_release_page);
    HID_I18N_FIELD(close_button);
    HID_I18N_FIELD(err_save_failed);
    HID_I18N_FIELD(err_nothing_to_save);
#undef HID_I18N_FIELD
}

struct Tables {
    Strings english;
    Strings chinese;

    Tables() {
        const Table english = parse(load_resource(kEnglishResource));
        const Table chinese = parse(load_resource(kChineseResource));
        apply(english, english, &this->english);
        apply(english, chinese, &this->chinese);
    }
};

const Tables& tables() {
    static const Tables instance;
    return instance;
}

} // namespace

const Strings& get(bool chinese) {
    return chinese ? tables().chinese : tables().english;
}

} // namespace i18n
