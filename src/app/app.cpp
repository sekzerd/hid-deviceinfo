#include "app/app.h"

#include "app/ui.h"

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

std::string bytes_summary(std::size_t out, std::size_t in) {
    return "OUT " + std::to_string(out) + " B  ·  IN " + std::to_string(in) + " B";
}

constexpr std::size_t kMaxReadBuffer = 32 * 1024;

} // namespace

App::App(ktui::Application& ui, std::shared_ptr<ktui::Window> window)
    : ui_(ui), window_(std::move(window)) {}

App::~App() { shutdown(); }

void App::start() {
    config_.load();

    vid_input.set(config_.vid);
    pid_input.set(config_.pid);
    write_buffer.set(config_.write_buffer);
    read_buffer.set(config_.read_buffer);
    auto_read.set(false);

    ui_.set_theme(ui::theme(config_.dark_mode));

    clear_device_info();
    error.set("");
    error_is_warning_ = false;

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

    stop_worker();
    close_device();

    config_.vid = vid_input.get();
    config_.pid = pid_input.get();
    config_.write_buffer = write_buffer.get();
    config_.read_buffer = read_buffer.get();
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
    stop_worker();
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

    error.set("");
    error_is_warning_ = false;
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
    error.set("");
    error_is_warning_ = false;
    apply_device_info(collections_[index]);

    if (auto_read.get()) {
        start_worker();
    }
}

void App::close_device() {
    stop_worker();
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
    status_detail.set(s.status_ready);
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

void App::fail(std::string message, bool warning) {
    error_is_warning_ = warning;
    error.set(std::move(message));
    schedule_rebuild();
}

void App::clear_error() {
    error.set("");
    error_is_warning_ = false;
    schedule_rebuild();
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

    std::string err;
    int written = -1;
    {
        std::lock_guard<std::mutex> lock(io_mutex_);
        written = library_.write(static_cast<std::size_t>(open_index_.load()),
                                 std::span<const std::uint8_t>(bytes.data(), bytes.size()), &err);
    }
    if (written < 0) {
        fail(std::string(strings().err_write_failed) + ": " + err);
        return;
    }

    out_bytes_ += bytes.size();
    transfer_summary.set(bytes_summary(out_bytes_, in_bytes_));

    error.set("");
    schedule_rebuild();
}

void App::read_once() {
    if (!has_device()) {
        fail(strings().err_no_device);
        return;
    }

    std::vector<std::uint8_t> report;
    std::string err;
    hidpp_bridge::ReadStatus status = hidpp_bridge::ReadStatus::timeout;
    {
        std::lock_guard<std::mutex> lock(io_mutex_);
        status = library_.read(static_cast<std::size_t>(open_index_.load()), 50ms, &report, &err);
    }

    if (status == hidpp_bridge::ReadStatus::ok && !report.empty()) {
        append_read(to_hex_string(report));
    } else if (status == hidpp_bridge::ReadStatus::error) {
        fail(std::string(strings().err_read_failed) + ": " + err);
    }
}

// Drops everything the receive box has accumulated. The log box shows a
// placeholder instead of the bound text while the buffer is empty, so the view
// has to be rebuilt to swap the placeholder back in. The OUT/IN counters stay:
// they report the traffic of the session, not the contents of the log.
void App::clear_read() {
    if (read_buffer.get().empty()) {
        return;
    }
    read_buffer.set(std::string());
    schedule_rebuild();
}

void App::set_auto_read(bool enabled) {
    auto_read.set(enabled);
    if (enabled) {
        if (!has_device()) {
            auto_read.set(false);
            fail(strings().err_no_device);
            return;
        }
        start_worker();
    } else {
        stop_worker();
    }
}

void App::start_worker() {
    if (worker_.joinable()) {
        worker_.join();
    }
    if (!has_device() || shutting_down_) {
        return;
    }

    worker_stop_ = false;
    const auto index = static_cast<std::size_t>(open_index_.load());
    worker_ = std::thread([this, index] {
        std::vector<std::uint8_t> report;
        std::string err;
        while (!worker_stop_.load()) {
            report.clear();
            hidpp_bridge::ReadStatus status = hidpp_bridge::ReadStatus::timeout;
            {
                std::lock_guard<std::mutex> lock(io_mutex_);
                status = library_.read(index, 100ms, &report, &err);
            }

            if (status == hidpp_bridge::ReadStatus::ok) {
                if (!report.empty()) {
                    const std::string hex = to_hex_string(report);
                    ui_.dispatcher().post_task([this, hex] {
                        if (!shutting_down_) {
                            append_read(hex);
                        }
                    });
                }
                continue;
            }
            if (status == hidpp_bridge::ReadStatus::timeout) {
                continue;
            }

            const std::string detail = err;
            ui_.dispatcher().post_task([this, detail] {
                if (shutting_down_) {
                    return;
                }
                auto_read.set(false);
                fail(std::string(strings().err_read_failed) + ": " + detail);
            });
            break;
        }
    });
}

void App::stop_worker() {
    worker_stop_ = true;
    if (worker_.joinable()) {
        worker_.join();
    }
}

void App::append_read(const std::string& hex) {
    if (hex.empty()) {
        return;
    }
    in_bytes_ += (hex.size() + 1) / 3;
    transfer_summary.set(bytes_summary(out_bytes_, in_bytes_));
    std::string text = read_buffer.get();
    // While the log is empty the box holds a bound text block that only exists
    // once the buffer went from empty to non-empty, so the first report of a
    // session needs the view rebuilt to show up at all.
    const bool was_empty = text.empty();
    if (!text.empty()) {
        text.push_back('\n');
    }
    text += hex;
    if (text.size() > kMaxReadBuffer) {
        text.erase(0, text.size() - kMaxReadBuffer);
        const std::size_t line = text.find('\n');
        if (line != std::string::npos) {
            text.erase(0, line + 1);
        }
    }
    read_buffer.set(text);
    if (was_empty) {
        schedule_rebuild();
    }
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
