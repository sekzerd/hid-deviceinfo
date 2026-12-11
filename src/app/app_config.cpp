#include "app/app_config.h"

#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

namespace {

std::wstring widen(const std::string& utf8) {
    if (utf8.empty()) {
        return {};
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                                         nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), size);
    return wide;
}

std::string narrow(const std::wstring& wide) {
    if (wide.empty()) {
        return {};
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                                         nullptr, 0, nullptr, nullptr);
    std::string utf8(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), utf8.data(), size,
                        nullptr, nullptr);
    return utf8;
}

std::string local_app_data() {
    wchar_t buffer[MAX_PATH * 2];
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", buffer,
                                                 static_cast<DWORD>(std::size(buffer)));
    if (length == 0 || length >= std::size(buffer)) {
        return {};
    }
    return narrow(std::wstring(buffer, length));
}

std::string home_directory() {
    wchar_t buffer[MAX_PATH * 2];
    const DWORD length = GetEnvironmentVariableW(L"USERPROFILE", buffer,
                                                 static_cast<DWORD>(std::size(buffer)));
    if (length == 0 || length >= std::size(buffer)) {
        return {};
    }
    return narrow(std::wstring(buffer, length));
}

bool read_file(const std::string& utf8_path, std::string* out) {
    const std::wstring path = widen(utf8_path);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 || size.QuadPart > (1 << 20)) {
        CloseHandle(file);
        return false;
    }

    out->resize(static_cast<std::size_t>(size.QuadPart));
    DWORD read = 0;
    const bool ok = out->empty() || (ReadFile(file, out->data(), static_cast<DWORD>(out->size()),
                                              &read, nullptr) != 0);
    CloseHandle(file);
    if (ok) {
        out->resize(read);
    }
    return ok;
}

bool write_file(const std::string& utf8_path, const std::string& text) {
    const std::wstring path = widen(utf8_path);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    const bool ok = text.empty() || (WriteFile(file, text.data(),
                                               static_cast<DWORD>(text.size()), &written, nullptr) != 0);
    CloseHandle(file);
    return ok;
}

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

// Values are single line in the file: newlines and backslashes are escaped.
std::string escape(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (const char c : value) {
        switch (c) {
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        default:
            out.push_back(c);
            break;
        }
    }
    return out;
}

std::string unescape(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '\\' || i + 1 >= value.size()) {
            out.push_back(value[i]);
            continue;
        }
        switch (value[++i]) {
        case 'n':
            out.push_back('\n');
            break;
        case 'r':
            out.push_back('\r');
            break;
        case '\\':
            out.push_back('\\');
            break;
        case '0':
            out.push_back('\0');
            break;
        case '"':
            out.push_back('"');
            break;
        default:
            out.push_back(value[i]);
            break;
        }
    }
    return out;
}

std::string unquote(const std::string& value) {
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        return unescape(value.substr(1, value.size() - 2));
    }
    return unescape(value);
}

void parse_ini(const std::string& text, AppConfig* config) {
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos) {
            end = text.size();
        }
        const std::string line = trim(text.substr(pos, end - pos));
        pos = end + 1;

        if (line.empty() || line[0] == ';' || line[0] == '[') {
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = trim(line.substr(0, equals));
        const std::string value = unquote(trim(line.substr(equals + 1)));

        if (key == "vid") {
            config->vid = value;
        } else if (key == "pid") {
            config->pid = value;
        } else if (key == "write_buffer") {
            config->write_buffer = value;
        } else if (key == "read_buffer") {
            config->read_buffer = value;
        } else if (key == "dark_mode") {
            config->dark_mode = value == "true" || value == "1";
        } else if (key == "language") {
            config->language = value;
        }
    }
}

} // namespace

std::string config_file_path() {
    const std::string base = local_app_data();
    if (base.empty()) {
        return "config.ini";
    }
    return base + "\\hid-deviceinfo\\config.ini";
}

bool system_prefers_dark() {
    DWORD value = 1;
    DWORD size = sizeof(value);
    const LSTATUS status = RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size);
    return status == ERROR_SUCCESS && value == 0;
}

void AppConfig::load() {
    std::string text;
    if (read_file(config_file_path(), &text)) {
        parse_ini(text, this);
        return;
    }

    // Older builds kept the settings in the user's home directory.
    const std::string home = home_directory();
    if (!home.empty()) {
        std::string legacy;
        if (read_file(home + "\\sino_timesync.ini", &legacy)) {
            parse_ini(legacy, this);
            return;
        }
    }

    language = "en";
    dark_mode = system_prefers_dark();
}

void AppConfig::save() const {
    const std::string path = config_file_path();
    const std::size_t slash = path.find_last_of('\\');
    if (slash != std::string::npos) {
        const std::wstring directory = widen(path.substr(0, slash));
        CreateDirectoryW(directory.c_str(), nullptr);
    }

    std::string text;
    text += "; hid-deviceinfo configuration\n";
    text += "vid=" + escape(vid) + "\n";
    text += "pid=" + escape(pid) + "\n";
    text += "write_buffer=" + escape(write_buffer) + "\n";
    text += "read_buffer=" + escape(read_buffer) + "\n";
    text += std::string("dark_mode=") + (dark_mode ? "true" : "false") + "\n";
    text += "language=" + escape(language) + "\n";

    write_file(path, text);
}
