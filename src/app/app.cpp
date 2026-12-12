#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#include "app/app.h"

#include "app/ui.h"
#include "app/update_check.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <ctime>

using namespace std::chrono_literals;

namespace {

std::string hex4(std::uint16_t value) {
    char buffer[8];
    std::snprintf(buffer, sizeof(buffer), "%04X", static_cast<unsigned>(value));
    return buffer;
}

std::string hex2(std::uint8_t value) {
    char buffer[4];
    std::snprintf(buffer, sizeof(buffer), "%02X", static_cast<unsigned>(value));
    return buffer;
}

// Accepts "55 65", "55,65", "0x55 0x65" and "5565"; an odd digit count is
// padded with a leading zero, exactly like the Qt build did.
std::vector<std::uint8_t> parse_hex_bytes(const std::string& text) {
    std::string digits;
    digits.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' || c == ':' ||
            c == '-' || c == '_') {
            continue;
        }
        if ((c == '0') && (i + 1 < text.size()) && (text[i + 1] == 'x' || text[i + 1] == 'X')) {
            ++i;
            continue;
        }
        if (!std::isxdigit(static_cast<unsigned char>(c))) {
            return {};
        }
        digits.push_back(c);
    }
    if (digits.empty()) {
        return {};
    }
    if (digits.size() % 2 != 0) {
        digits.insert(digits.begin(), '0');
    }

    std::vector<std::uint8_t> bytes;
    bytes.reserve(digits.size() / 2);
    for (std::size_t i = 0; i + 1 < digits.size(); i += 2) {
        unsigned value = 0;
        if (std::sscanf(digits.c_str() + i, "%2x", &value) != 1) {
            return {};
        }
        bytes.push_back(static_cast<std::uint8_t>(value));
    }
    return bytes;
}

std::string to_hex_string(const std::vector<std::uint8_t>& data) {
    std::string out;
    out.reserve(data.size() * 3);
    for (std::size_t i = 0; i < data.size(); ++i) {
        if (i != 0) {
            out.push_back(' ');
        }
        out += hex2(data[i]);
    }
    return out;
}

bool parse_hex_id(std::string text, std::uint16_t* value) {
    // Trim surrounding blanks, then an optional 0x prefix.
    const std::size_t first = text.find_first_not_of(" \t");
    const std::size_t last = text.find_last_not_of(" \t");
    if (first == std::string::npos) {
        return false;
    }
    text = text.substr(first, last - first + 1);
    if (text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text.erase(0, 2);
    }
    if (text.empty() || text.size() > 4) {
        return false;
    }
    for (const char c : text) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    unsigned parsed = 0;
    if (std::sscanf(text.c_str(), "%x", &parsed) != 1 || parsed > 0xFFFFu) {
        return false;
    }
    *value = static_cast<std::uint16_t>(parsed);
    return true;
}

// Multi-collection devices report interface_number == -1 and share their
// VID:PID and usage pair, so fall back to the "colNN" token of the device path
// to keep the entries of one device distinguishable in the picker.
std::string collection_tag(const std::string& path) {
    const std::size_t pos = path.find("&col");
    if (pos != std::string::npos && pos + 5 < path.size()) {
        return path.substr(pos + 1, 5);
    }
    return {};
}

std::string device_label(const hidpp_bridge::CollectionInfo& info) {
    std::string label = hex4(info.vendor_id) + ":" + hex4(info.product_id) + " · " +
                        hex4(info.usage_page) + ":" + hex4(info.usage);
    if (!info.product.empty()) {
        label += " · " + info.product;
    }
    if (info.interface_number >= 0) {
        label += " · #" + std::to_string(info.interface_number);
    } else {
        const std::string tag = collection_tag(info.path);
        if (!tag.empty()) {
            label += " · " + tag;
        }
    }
    return label;
}

// "12:04:31" for the "refreshed at" caption of the device card.
std::string local_time_hms() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", local.tm_hour, local.tm_min,
                  local.tm_sec);
    return buffer;
}

// "2026-12-12 12:04:31.123" stamps one log entry. The date is part of it because
// the exported file outlives the session, while the on-screen list only shows the
// time of day.
std::string local_stamp_ms() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
    const auto fraction =
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    std::tm local{};
    localtime_s(&local, &seconds);
    char buffer[40];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                  local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour,
                  local.tm_min, local.tm_sec, static_cast<int>(fraction.count()));
    return buffer;
}

// "20261212-113015" for the default file name of a saved log.
std::string local_stamp() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char buffer[24];
    std::snprintf(buffer, sizeof(buffer), "%04d%02d%02d-%02d%02d%02d", local.tm_year + 1900,
                  local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec);
    return buffer;
}

// "2026-12-12 11:30:15" for the header of a saved log.
std::string local_date_time() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d", local.tm_year + 1900,
                  local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec);
    return buffer;
}

// Plain ASCII text file: the exported log carries English labels only, so it
// needs neither a BOM nor an encoding hint.
bool write_text_file(const std::string& utf8_path, const std::string& text, std::string* error) {
    const int wide_length =
        MultiByteToWideChar(CP_UTF8, 0, utf8_path.c_str(), -1, nullptr, 0);
    if (wide_length <= 0) {
        *error = "invalid path";
        return false;
    }
    std::wstring wide(static_cast<std::size_t>(wide_length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8_path.c_str(), -1, wide.data(), wide_length);

    const HANDLE file = CreateFileW(wide.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        *error = "CreateFile failed: " + std::to_string(GetLastError());
        return false;
    }

    const std::string& bytes = text;
    DWORD written = 0;
    const bool ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written,
                              nullptr) != 0 &&
                    written == bytes.size();
    CloseHandle(file);
    if (!ok) {
        *error = "WriteFile failed: " + std::to_string(GetLastError());
    }
    return ok;
}

// Hands a URL to the shell: the update dialog links to the release page.
void open_in_browser(const std::string& url) {
    if (url.empty()) {
        return;
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, url.c_str(), -1, nullptr, 0);
    if (size <= 0) {
        return;
    }
    std::wstring wide(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, url.c_str(), -1, wide.data(), size);
    ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

// "0.2.0" out of "HID Tool v0.2.0": the first run of digits and dots.
std::string version_from_label(const std::string& label) {
    std::size_t begin = std::string::npos;
    for (std::size_t i = 0; i < label.size(); ++i) {
        if (label[i] >= '0' && label[i] <= '9') {
            begin = i;
            break;
        }
    }
    if (begin == std::string::npos) {
        return {};
    }
    std::size_t end = begin;
    while (end < label.size() && ((label[end] >= '0' && label[end] <= '9') || label[end] == '.')) {
        ++end;
    }
    return label.substr(begin, end - begin);
}

std::string bytes_summary(std::size_t out, std::size_t in) {
    return "OUT " + std::to_string(out) + " B  ·  IN " + std::to_string(in) + " B";
}

// The logs are a rolling window: a long auto-read session must not grow
// without bound.
constexpr std::size_t kMaxLogEntries = 500;

} // namespace

App::App(ktui::Application& ui, std::shared_ptr<ktui::Window> window)
    : ui_(ui), window_(std::move(window)) {}

App::~App() { shutdown(); }

void App::start() {
    config_.load();

    vid_input.set(config_.vid);
    pid_input.set(config_.pid);
    write_buffer.set(config_.write_buffer);
    auto_read.set(false);

    ui_.set_theme(ui::theme(config_.dark_mode));

    clear_device_info();

    out_bytes_ = 0;
    in_bytes_ = 0;
    transfer_summary.set(bytes_summary(0, 0));
    send_size_text.set(std::to_string(parse_hex_bytes(write_buffer.get()).size()) + " B");

    apply_window_title();

    // The log area is sized from the client height, so a vertical resize has to
    // rebuild the tree; horizontal resizes are handled by the layout itself.
    if (window_) {
        window_->on_resize([this](ktui::Vec2 size) {
            if (std::abs(size.y - last_resize_height_) < 8.0f) {
                return;
            }
            last_resize_height_ = size.y;
            schedule_rebuild();
        });
    }

    enumerate(false);
    started_ = true;
    rebuild();
}

void App::shutdown() {
    if (shutting_down_) {
        return;
    }
    shutting_down_ = true;

    // The check uses short HTTP timeouts, so joining here cannot block for long.
    if (update_thread_.joinable()) {
        update_thread_.join();
    }
    update_running_ = false;

    close_device();

    config_.vid = vid_input.get();
    config_.pid = pid_input.get();
    config_.write_buffer = write_buffer.get();
    config_.save();
}

const i18n::Strings& App::strings() const { return i18n::get(chinese()); }

bool App::chinese() const { return config_.chinese(); }

void App::rebuild() {
    if (!window_) {
        return;
    }
    window_->set_content(ui::build(*this));
}

void App::schedule_rebuild() {
    if (!started_ || shutting_down_) {
        return;
    }
    if (rebuild_pending_.exchange(true)) {
        return;
    }
    ui_.dispatcher().post_task([this] {
        rebuild_pending_ = false;
        if (!shutting_down_) {
            rebuild();
        }
    });
}

void App::refresh(bool by_vid_pid) {
    enumerate(by_vid_pid);
    schedule_rebuild();
}

bool App::enumerate(bool by_vid_pid) {
    // Drops the open handle and joins the I/O thread before touching the library.
    close_device();

    std::string err;
    if (!library_.refresh(&err)) {
        fail(std::string(strings().err_read_failed) + ": " + err);
        return false;
    }
    collections_ = library_.collections();

    std::uint16_t want_vid = 0;
    std::uint16_t want_pid = 0;
    if (by_vid_pid) {
        if (!parse_hex_id(vid_input.get(), &want_vid) ||
            !parse_hex_id(pid_input.get(), &want_pid)) {
            labels_.clear();
            rows_.clear();
            fail(strings().err_invalid_vid_pid);
            return false;
        }
    }

    labels_.clear();
    rows_.clear();
    for (std::size_t i = 0; i < collections_.size(); ++i) {
        const hidpp_bridge::CollectionInfo& info = collections_[i];
        if (by_vid_pid && (info.vendor_id != want_vid || info.product_id != want_pid)) {
            continue;
        }
        labels_.push_back(device_label(info));
        rows_.push_back(i);
    }

    if (rows_.empty()) {
        fail(strings().err_no_devices, true);
        return true;
    }

    open_row(0);
    return true;
}

void App::select_row(int row) {
    if (has_device() && static_cast<long long>(row) == open_index_.load()) {
        return;
    }
    open_row(row);
    schedule_rebuild();
}

void App::open_row(int row) {
    close_device();
    if (row < 0 || static_cast<std::size_t>(row) >= rows_.size()) {
        return;
    }

    const std::size_t index = rows_[static_cast<std::size_t>(row)];
    std::string err;
    if (!library_.open(index, &err)) {
        selected_row_ = row;
        fail(std::string(strings().err_open_failed) + ": " + err);
        return;
    }

    open_index_ = static_cast<long long>(index);
    selected_row_ = row;
    apply_device_info(collections_[index]);

    // The I/O thread runs for as long as the device is open, so a send never has
    // to wait for one to start.
    start_io();
}

void App::close_device() {
    // Join the I/O thread before the handle goes away.
    stop_io();
    const long long index = open_index_.exchange(-1);
    if (index >= 0) {
        library_.close(static_cast<std::size_t>(index));
    }
    selected_row_ = -1;
    clear_device_info();
}

void App::apply_device_info(const hidpp_bridge::CollectionInfo& info) {
    const i18n::Strings& s = strings();
    const ktui::Theme& theme = ui_.current_theme();

    path_text.set(info.path.empty() ? s.no_device : info.path);
    product_text.set(info.product.empty() ? s.no_device : info.product);
    manufacturer_text.set(info.manufacturer.empty() ? s.no_device : info.manufacturer);
    serial_text.set(info.serial_number.empty() ? s.no_device : info.serial_number);
    vid_hex.set(hex4(info.vendor_id));
    pid_hex.set(hex4(info.product_id));
    interface_text.set(info.interface_number >= 0 ? std::to_string(info.interface_number)
                                                  : s.no_device);
    release_text.set(hex4(info.release_number));
    version_text.set(hex4(info.version_number));
    usage_text.set(hex4(info.usage));
    usage_page_text.set(hex4(info.usage_page));
    report_lengths_text.set("IN " + std::to_string(info.input_length) + "  ·  OUT " +
                            std::to_string(info.output_length) + "  ·  FEATURE " +
                            std::to_string(info.feature_length));

    status_text.set(s.status_connected);
    status_color.set(theme.colors.success);
    status_detail.set("");
    refreshed_text.set(s.refreshed_at + " " + local_time_hms());
}

void App::clear_device_info() {
    const i18n::Strings& s = strings();
    const ktui::Theme& theme = ui_.current_theme();

    path_text.set(s.no_device);
    product_text.set(s.no_device);
    manufacturer_text.set(s.no_device);
    serial_text.set(s.no_device);
    vid_hex.set(s.no_device);
    pid_hex.set(s.no_device);
    interface_text.set(s.no_device);
    release_text.set(s.no_device);
    version_text.set(s.no_device);
    usage_text.set(s.no_device);
    usage_page_text.set(s.no_device);
    report_lengths_text.set(s.no_device);

    status_text.set(s.status_disconnected);
    status_color.set(theme.colors.text_muted);
    status_detail.set(s.status_idle);
    refreshed_text.set(s.refreshed_at + " " + local_time_hms());
}

// Notices float over the page as WinUI toasts. An inline banner would reflow the
// fixed-height card layout every time a write or a read failed.
void App::notify(std::string message, ktui::ToastSeverity severity) {
    if (message.empty()) {
        return;
    }
    // Deferred: the toast host positions itself against the active window, and
    // startup notices are raised while start() is still building the view.
    ui_.dispatcher().post_task([this, message = std::move(message), severity] {
        if (shutting_down_) {
            return;
        }
        ktui::Toast toast(std::move(message));
        toast.severity(severity)
            // Top right, Win11 notification style: notices stack under the
            // title bar instead of covering the transfer card at the bottom.
            .placement(ktui::ToastPlacement::TopRight)
            .duration_sec(severity == ktui::ToastSeverity::Error ? 6.0f : 3.5f);
        toast.show();
    });
}

void App::fail(std::string message, bool warning) {
    notify(std::move(message),
           warning ? ktui::ToastSeverity::Warning : ktui::ToastSeverity::Error);
}

void App::note_write_buffer(const std::string& value) {
    write_buffer.set(value);
    send_size_text.set(std::to_string(parse_hex_bytes(value).size()) + " B");
}

void App::send_hex() {
    if (!has_device()) {
        fail(strings().err_no_device);
        return;
    }

    const std::vector<std::uint8_t> bytes = parse_hex_bytes(write_buffer.get());
    if (bytes.empty()) {
        fail(strings().err_empty_hex);
        return;
    }

    // Hand the report to the I/O thread and return: the click handler must not
    // wait for the driver, and a stuck write must not freeze the window.
    bool queued = false;
    {
        std::lock_guard<std::mutex> lock(io_mutex_);
        queued = !io_stop_ && io_thread_.joinable();
        if (queued) {
            pending_writes_.push_back(bytes);
        }
    }
    if (!queued) {
        fail(strings().err_no_device);
        return;
    }
    io_cv_.notify_one();
}

void App::read_once() {
    if (!has_device()) {
        fail(strings().err_no_device);
        return;
    }

    bool queued = false;
    {
        std::lock_guard<std::mutex> lock(io_mutex_);
        queued = !io_stop_ && io_thread_.joinable();
        if (queued) {
            ++pending_reads_;
        }
    }
    if (!queued) {
        fail(strings().err_no_device);
        return;
    }
    io_cv_.notify_one();
}

// Drops the receive history. The bound list applies the reset itself, so the
// view needs no rebuild.
void App::clear_read() {
    if (recv_log_.empty()) {
        return;
    }
    recv_log_.clear();
    in_bytes_ = 0;
    transfer_summary.set(bytes_summary(out_bytes_, in_bytes_));
}

void App::set_auto_read(bool enabled) {
    if (enabled && !has_device()) {
        auto_read.set(false);
        fail(strings().err_no_device);
        return;
    }
    auto_read.set(enabled);
    // Wake the I/O thread; it decides what to do from the flag alone.
    {
        std::lock_guard<std::mutex> lock(io_mutex_);
        auto_read_active_ = enabled;
    }
    io_cv_.notify_all();
}

// Starts the I/O thread for the currently open device. Called after a device was
// opened; the thread lives as long as the device stays open, independent of
// auto-read, so a write never has to spawn a thread of its own.
void App::start_io() {
    if (io_thread_.joinable()) {
        io_thread_.join();
    }
    if (!has_device() || shutting_down_) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(io_mutex_);
        io_stop_ = false;
        pending_writes_.clear();
        pending_reads_ = 0;
        auto_read_active_ = auto_read.get();
    }

    const auto index = static_cast<std::size_t>(open_index_.load());
    io_thread_ = std::thread([this, index] { io_loop(index); });
}

// Stops the I/O thread and waits for it. After this returns the device handle is
// guaranteed to be idle, so callers may close or replace it.
void App::stop_io() {
    {
        std::lock_guard<std::mutex> lock(io_mutex_);
        io_stop_ = true;
        auto_read_active_ = false;
        pending_reads_ = 0;
    }
    io_cv_.notify_all();
    if (io_thread_.joinable()) {
        io_thread_.join();
    }
}

// The only place the device is read or written. Requests arrive through the
// queue; results go back to the UI thread through the dispatcher.
void App::io_loop(std::size_t index) {
    std::vector<std::uint8_t> report;
    std::string err;

    while (true) {
        std::vector<std::uint8_t> write_bytes;
        bool want_read = false;
        {
            std::unique_lock<std::mutex> lock(io_mutex_);
            io_cv_.wait_for(lock, 50ms, [this] {
                return io_stop_ || !pending_writes_.empty() || pending_reads_ > 0 ||
                       auto_read_active_;
            });
            if (io_stop_) {
                return;
            }
            if (!pending_writes_.empty()) {
                write_bytes = std::move(pending_writes_.front());
                pending_writes_.pop_front();
            }
            if (pending_reads_ > 0) {
                --pending_reads_;
                want_read = true;
            }
            want_read = want_read || auto_read_active_;
        }

        // Writes first: they are what the user is waiting on, and they are the
        // only requests that can be answered without waiting for the device.
        if (!write_bytes.empty()) {
            const int written = library_.write(
                index, std::span<const std::uint8_t>(write_bytes.data(), write_bytes.size()), &err);
            const std::string detail = err;
            ui_.dispatcher().post_task([this, write_bytes, written, detail] {
                if (!shutting_down_) {
                    on_write_done(write_bytes, written, detail);
                }
            });
            continue;
        }

        if (!want_read) {
            continue;
        }

        report.clear();
        const hidpp_bridge::ReadStatus status = library_.read(index, 50ms, &report, &err);
        if (status == hidpp_bridge::ReadStatus::ok) {
            if (!report.empty()) {
                const std::string hex = to_hex_string(report);
                const std::size_t bytes = report.size();
                ui_.dispatcher().post_task([this, hex, bytes] {
                    if (!shutting_down_) {
                        append_read(hex, bytes);
                    }
                });
            }
            continue;
        }
        if (status == hidpp_bridge::ReadStatus::timeout) {
            continue;
        }

        // A hard error ends the auto-read session but keeps the thread alive so
        // queued writes still reach the device.
        {
            std::lock_guard<std::mutex> lock(io_mutex_);
            auto_read_active_ = false;
        }
        const std::string detail = err;
        ui_.dispatcher().post_task([this, detail] {
            if (shutting_down_) {
                return;
            }
            auto_read.set(false);
            fail(std::string(strings().err_read_failed) + ": " + detail);
        });
    }
}

// Runs on the UI thread once the I/O thread finished a write.
void App::on_write_done(const std::vector<std::uint8_t>& bytes, int written,
                        const std::string& detail) {
    if (written < 0) {
        std::string message(strings().err_write_failed);
        if (!detail.empty()) {
            message += ": " + detail;
        }
        fail(std::move(message));
        return;
    }

    out_bytes_ += static_cast<std::size_t>(written);
    transfer_summary.set(bytes_summary(out_bytes_, in_bytes_));

    // Log what actually left the endpoint, not what was typed: a short write is
    // exactly the case the log has to make visible.
    const std::size_t shown = std::min(static_cast<std::size_t>(written), bytes.size());
    push_entry(sent_log_,
               to_hex_string(std::vector<std::uint8_t>(
                   bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(shown))),
               shown);
}

void App::push_entry(ktui::ObservableList<TransferEntry>& log, const std::string& hex,
                     std::size_t bytes) {
    if (hex.empty()) {
        return;
    }
    // Newest first: the tail of the list is where rows fall off the cap.
    const std::string stamp = local_stamp_ms();
    // The row column is narrow, so it shows "HH:MM:SS.mmm" (11 chars in).
    const std::string time = stamp.size() > 11 ? stamp.substr(11) : stamp;
    log.insert(0, TransferEntry{time, stamp, hex, bytes});
    while (log.size() > kMaxLogEntries) {
        log.erase(log.size() - 1);
    }
}

void App::append_read(const std::string& hex, std::size_t bytes) {
    if (hex.empty()) {
        return;
    }
    in_bytes_ += bytes;
    transfer_summary.set(bytes_summary(out_bytes_, in_bytes_));
    push_entry(recv_log_, hex, bytes);
}

// <timestamp>  <hex bytes>, one line per report, oldest first so the file reads
// chronologically even though the on-screen lists are newest first.
void App::save_transfer_log() {
    if (sent_log_.empty() && recv_log_.empty()) {
        fail(strings().err_nothing_to_save, true);
        return;
    }

    ktui::FileDialogOptions options;
    options.kind = ktui::FileDialogKind::SaveFile;
    options.title = strings().save;
    options.default_name = "hid-log-" + local_stamp() + ".txt";
    options.filters.push_back(ktui::FileFilter{strings().text_files, "*.txt"});

    const ktui::FileDialogResult result = ktui::FileDialog::show_sync(options);
    if (!result.accepted) {
        return;
    }

    std::string err;
    if (!write_log_file(result.first_path(), &err)) {
        fail(std::string(strings().err_save_failed) + ": " + err);
        return;
    }

    notify(std::string(strings().saved_to) + " " + result.first_path(),
           ktui::ToastSeverity::Success);
}

bool App::write_log_file(const std::string& path, std::string* error) {
    // The file is plain ASCII: it is meant to be grepped, diffed and pasted into
    // issue trackers, so the labels stay English whatever the UI language is.
    std::string text;
    text += "# hid-deviceinfo transfer log\n";
    text += "# version: " + strings().version_label + "\n";
    text += "# device: " + path_text.get() + "\n";
    text += "# exported: " + local_stamp_ms() + "\n\n";

    const auto write_section = [&text](const std::string& title,
                                       const ktui::ObservableList<TransferEntry>& log) {
        text += "[" + title + "] " + std::to_string(log.size()) + "\n";
        // The list is newest first; a file is read top-down, so walk it backwards.
        for (std::size_t i = log.size(); i > 0; --i) {
            const TransferEntry& entry = log[i - 1];
            text += entry.stamp + "  " + entry.hex + "\n";
        }
        text += "\n";
    };

    write_section("sent", sent_log_);
    write_section("received", recv_log_);

    return write_text_file(path, text, error);
}

std::string App::current_version() const {
    return version_from_label(strings().version_label);
}

// The HTTP request is blocking, so it runs on its own thread; the result comes
// back through the dispatcher and is shown in a ContentDialog.
void App::check_for_update() {
    if (update_running_) {
        return;
    }
    if (update_thread_.joinable()) {
        update_thread_.join();
    }
    update_running_ = true;
    schedule_rebuild();  // the status bar chip switches to "checking..."

    update_thread_ = std::thread([this] {
        // The release API alone would report an old version while a newer tag is
        // already pushed, so both lists are consulted.
        const update_check::Result result = update_check::fetch_newest(
            "https://api.github.com/repos/sekzerd/hid-deviceinfo/releases/latest",
            "https://api.github.com/repos/sekzerd/hid-deviceinfo/tags?per_page=100",
            "https://github.com/sekzerd/hid-deviceinfo/releases");
        const bool ok = result.ok;
        std::string version = result.version;
        std::string url = result.url;
        std::string error = result.error;
        ui_.dispatcher().post_task([this, ok, version, url, error] {
            if (shutting_down_) {
                return;
            }
            finish_update_check(ok, version, url, error);
        });
    });
}

void App::finish_update_check(bool ok, std::string version, std::string url, std::string error) {
    update_running_ = false;
    schedule_rebuild();

    const i18n::Strings& s = strings();

    ktui::ContentDialog dialog(s.update_title);
    dialog.content_widget(ui::update_dialog_content(*this, current_version(), version, ok, error))
        .width(440.0f)
        .close_button_text(s.close_button);
    if (ok && !url.empty()) {
        dialog.primary_button_text(s.open_release_page);
    }
    dialog.on_result([url](ktui::ContentDialogResult result) {
        if (result == ktui::ContentDialogResult::Primary) {
            open_in_browser(url);
        }
    });
    dialog.show();
}

void App::toggle_theme() {
    config_.dark_mode = !config_.dark_mode;
    ui_.set_theme(ui::theme(config_.dark_mode));
    clear_device_info();
    if (has_device()) {
        apply_device_info(collections_[static_cast<std::size_t>(open_index_.load())]);
    }
    config_.save();
    schedule_rebuild();
}

void App::apply_window_title() {
    if (window_) {
        window_->set_title(strings().app_title);
    }
}

void App::set_language(bool chinese_language) {
    if (chinese_language == chinese()) {
        return;
    }
    config_.language = chinese_language ? "zh" : "en";
    apply_window_title();
    clear_device_info();
    if (has_device()) {
        apply_device_info(collections_[static_cast<std::size_t>(open_index_.load())]);
    }
    config_.save();
    schedule_rebuild();
}

void App::toggle_language() {
    set_language(!chinese());
}

float App::client_height() const {
    return window_ ? window_->size().y : 995.0f;
}
