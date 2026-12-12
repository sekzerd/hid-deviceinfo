// Application state and behaviour: everything the KTUI view binds to.
//
// The view is rebuilt from scratch whenever the device list, the language or
// the theme changes; the values the user typed and everything the selected
// device reports live in the Property objects below, which outlive every
// widget tree.
#ifndef APP_H
#define APP_H

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <ktui/ktui.hpp>

#include "app/app_config.h"
#include "app/i18n.h"
#include "hid/hidpp_bridge.h"

namespace ktui {
class Window;
}

// One row of the send/receive logs: when a report crossed the wire and what it
// carried. The lists are newest first, so the latest report is always on screen
// without scrolling the virtual list (a virtualized list does not follow its
// tail by itself).
struct TransferEntry {
    std::string time;   // "10:32:41.123": what the list column shows
    std::string stamp;  // "2026-12-12 10:32:41.123": what the export writes
    std::string hex;    // "55 65 01"
    std::size_t bytes{0};
};

class App {
public:
    App(ktui::Application& ui, std::shared_ptr<ktui::Window> window);
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // Loads the configuration, applies the theme and performs the first
    // device enumeration.
    void start();
    // Stops background work and persists the configuration.
    void shutdown();

    // ---- actions wired to widgets ------------------------------------------
    void refresh(bool by_vid_pid);
    void select_row(int row);
    void send_hex();
    void read_once();
    void clear_read();
    // Writes both logs to a text file chosen in a save dialog.
    void save_transfer_log();
    // Asks the GitHub releases API for the newest published tag and reports the
    // result in a dialog. Runs the request on its own thread.
    void check_for_update();
    void set_auto_read(bool enabled);
    void toggle_theme();
    void toggle_language();
    // The language picker selects an entry instead of toggling.
    void set_language(bool chinese);
    // Client height in DIP, so the view can size the log area to the window.
    [[nodiscard]] float client_height() const;
    // Keeps the "n B" payload counter in sync with the send box.
    void note_write_buffer(const std::string& value);

    // ---- read-only state used while building the view ----------------------
    [[nodiscard]] const i18n::Strings& strings() const;
    [[nodiscard]] bool chinese() const;
    [[nodiscard]] const std::vector<std::string>& device_labels() const { return labels_; }
    [[nodiscard]] int selected_row() const { return selected_row_; }
    [[nodiscard]] ktui::ObservableList<TransferEntry>& sent_log() { return sent_log_; }
    [[nodiscard]] ktui::ObservableList<TransferEntry>& received_log() { return recv_log_; }
    // "0.2.0": the version the build reports, taken from the i18n version label.
    [[nodiscard]] std::string current_version() const;
    [[nodiscard]] bool update_check_running() const { return update_running_; }

    // ---- bound properties ---------------------------------------------------
    ktui::Property<std::string> path_text;
    ktui::Property<std::string> product_text;
    ktui::Property<std::string> manufacturer_text;
    ktui::Property<std::string> serial_text;
    ktui::Property<std::string> vid_hex;
    ktui::Property<std::string> pid_hex;
    ktui::Property<std::string> interface_text;
    ktui::Property<std::string> release_text;
    ktui::Property<std::string> version_text;
    ktui::Property<std::string> usage_text;
    ktui::Property<std::string> usage_page_text;
    ktui::Property<std::string> report_lengths_text;
    ktui::Property<std::string> status_text;
    ktui::Property<std::string> status_detail;
    ktui::Property<std::string> refreshed_text;
    ktui::Property<std::string> transfer_summary;
    ktui::Property<std::string> send_size_text;
    ktui::Property<ktui::Color> status_color;
    ktui::Property<std::string> vid_input;
    ktui::Property<std::string> pid_input;
    ktui::Property<std::string> write_buffer;
    ktui::Property<bool> auto_read;

private:
    void rebuild();
    void schedule_rebuild();
    void apply_window_title();

    bool enumerate(bool by_vid_pid);
    void open_row(int row);
    void close_device();
    void apply_device_info(const hidpp_bridge::CollectionInfo& info);
    void clear_device_info();

    // Notices (errors, warnings, save confirmations) are WinUI toasts floating
    // over the page: an inline banner would push the fixed-height cards around
    // every time a write or a read failed.
    void notify(std::string message, ktui::ToastSeverity severity);
    void fail(std::string message, bool warning = false);
    void finish_update_check(bool ok, std::string version, std::string url,
                             std::string error);

    // ---- device I/O thread -------------------------------------------------
    // Every read and write runs on one dedicated thread. The UI thread only
    // enqueues requests, so a slow or stuck transfer can never block the window;
    // the device handle is only touched while that thread is stopped.
    void start_io();
    void stop_io();
    void io_loop(std::size_t index);
    void on_write_done(const std::vector<std::uint8_t>& bytes, int written,
                       const std::string& detail);
    // Prepends one entry to a log (newest first) and drops the oldest beyond the cap.
    void push_entry(ktui::ObservableList<TransferEntry>& log, const std::string& hex,
                    std::size_t bytes);
    void append_read(const std::string& hex, std::size_t bytes);
    bool write_log_file(const std::string& path, std::string* error);

    [[nodiscard]] bool has_device() const { return open_index_.load() >= 0; }

    ktui::Application& ui_;
    std::shared_ptr<ktui::Window> window_;
    AppConfig config_;
    hidpp_bridge::Library library_;
    std::vector<hidpp_bridge::CollectionInfo> collections_;
    std::vector<std::string> labels_;
    std::vector<std::size_t> rows_;
    // Transfer history, newest first; the view binds these directly through
    // ObservableList so a new report only redraws its own row.
    ktui::ObservableList<TransferEntry> sent_log_;
    ktui::ObservableList<TransferEntry> recv_log_;
    int selected_row_{-1};
    std::atomic<long long> open_index_{-1};
    std::thread io_thread_;
    // Guards the request queue and the two flags below; never held across I/O.
    std::mutex io_mutex_;
    std::condition_variable io_cv_;
    std::deque<std::vector<std::uint8_t>> pending_writes_;
    std::size_t pending_reads_{0};
    bool io_stop_{false};
    bool auto_read_active_{false};
    bool started_{false};
    bool shutting_down_{false};
    std::atomic<bool> rebuild_pending_{false};
    std::thread update_thread_;
    bool update_running_{false};
    float last_resize_height_{0.0f};
    std::size_t out_bytes_{0};
    std::size_t in_bytes_{0};
};

#endif // APP_H
