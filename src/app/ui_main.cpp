// The whole window content, rebuilt from App state.
//
// Geometry, spacing and colours are taken from the design document
// (Untitled.fig, canvas "10 · 主窗口"): a 1180x734 window, 16 px page padding,
// 12 px between cards, cards on a 12 px radius with a 1 px border, and the
// Lucide outline icon set at 1.5 px stroke.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "app/ui.h"

#include "app/app.h"
#include "app/update_check.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

using namespace ktui;

namespace ui {
namespace {

// ---------------------------------------------------------------- tokens

constexpr const char* kMono = "Cascadia Mono";

// Spacing scale. The design document uses a 16/12 rhythm; the page is dialled
// one step tighter here so the cards fill the window instead of floating in it.
constexpr float kPagePadding = 12.0f;    // window edge -> cards
constexpr float kCardGap = 10.0f;        // card -> card
constexpr float kCardPadding = 12.0f;    // card edge -> content
constexpr float kInnerGap = 10.0f;       // rows inside a card
constexpr float kHeaderPadding = 8.0f;  // page header block
constexpr float kRowGap = 12.0f;         // controls sharing one row
constexpr float kGridColumnGap = 20.0f;  // detail grid columns
constexpr float kGridRowGap = 6.0f;     // detail grid rows

// Everything on the page except the transfer card: page padding, header block,
// the two information cards, the card gaps and the status bar. Measured from the
// running window; the transfer card closes the page exactly at any height.
//
// The transfer card is a header (title + save) over two columns. The send column
// stacks its input above a short history; the receive column spends that room on
// its log instead, so both footers sit on the same line.
constexpr float kTransferGap = 8.0f;      // rows inside a transfer column
constexpr float kFieldRowHeight = 22.0f;  // 14 px caption row
constexpr float kLogRowHeight = 22.0f;    // one log entry
constexpr float kSendInputHeight = 56.0f;
constexpr float kSendLogHeight = 110.0f;
constexpr float kReceiveLogHeight = 174.0f;
constexpr float kTransferHeaderHeight = 30.0f;
constexpr float kTransferColumnHeight = kFieldRowHeight + kSendInputHeight + 36.0f +
                                        kSendLogHeight + 3.0f * kTransferGap;
constexpr float kTransferCardHeight =
    2.0f * kCardPadding + kTransferHeaderHeight + kInnerGap + kTransferColumnHeight;

Color rgb(unsigned value) {
    return Color{static_cast<float>((value >> 16) & 0xFFu) / 255.0f,
                 static_cast<float>((value >> 8) & 0xFFu) / 255.0f,
                 static_cast<float>(value & 0xFFu) / 255.0f, 1.0f};
}

Color mix(const Color& a, const Color& b, float t) {
    return Color{a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t,
                 a.a + (b.a - a.a) * t};
}

// "Colour" board of the design document, light and dark variants.
struct Palette {
    Color page;          // window / page background
    Color card;          // card and control surface
    Color inset;         // inset field, path strip, read-only log
    Color border;
    Color text;
    Color muted;
    Color primary;
    Color primary_hover;
    Color on_primary;
    Color success;
    Color warning;
    Color danger;
    Color info;
    bool dark{false};
};

Palette palette(bool dark) {
    Palette result{};
    if (dark) {
        result = Palette{rgb(0x25292F), rgb(0x383E45), rgb(0x25292F), rgb(0x4C535C),
                         rgb(0xF4F5F7), rgb(0xB4BBC4), rgb(0x3E78FF), rgb(0x6B9BFF),
                         rgb(0x25292F), rgb(0x4DCA6F), rgb(0xFF9F4D), rgb(0xFF6257),
                         rgb(0x41AAEF)};
    } else {
        result = Palette{rgb(0xF4F5F7), rgb(0xFFFFFF), rgb(0xF4F5F7), rgb(0xD0D5DB),
                         rgb(0x25292F), rgb(0x626A74), rgb(0x2259E3), rgb(0x1543BB),
                         rgb(0xFFFFFF), rgb(0x16A34A), rgb(0xD97706), rgb(0xDC2626),
                         rgb(0x0284C7)};
    }
    result.dark = dark;
    return result;
}

// ------------------------------------------------------- application icon

// The .ico embedded as IDI_APPICON in app.rc, decoded once through Win32 and
// shared by the header logo and the title bar (KTUI has no icon helper).
constexpr int kAppIconResource = 101;

std::shared_ptr<ImageBuffer> decode_icon(int size) {
    HICON handle = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),
                                                 MAKEINTRESOURCEW(kAppIconResource), IMAGE_ICON,
                                                 size, size, LR_DEFAULTCOLOR));
    if (!handle) {
        return nullptr;
    }

    std::shared_ptr<ImageBuffer> result;
    ICONINFO info{};
    if (GetIconInfo(handle, &info)) {
        BITMAP bitmap{};
        if (info.hbmColor != nullptr && GetObjectW(info.hbmColor, sizeof(bitmap), &bitmap) != 0 &&
            bitmap.bmWidth > 0 && bitmap.bmHeight > 0) {
            const int width = bitmap.bmWidth;
            const int height = bitmap.bmHeight;

            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = width;
            bmi.bmiHeader.biHeight = -height;  // top-down
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;

            std::vector<uint8_t> bgra(static_cast<std::size_t>(width) * height * 4u);
            HDC dc = CreateCompatibleDC(nullptr);
            const int lines =
                GetDIBits(dc, info.hbmColor, 0, static_cast<UINT>(height), bgra.data(), &bmi,
                          DIB_RGB_COLORS);
            DeleteDC(dc);

            if (lines == height) {
                std::vector<uint8_t> rgba(bgra.size());
                bool opaque_alpha = false;
                for (std::size_t i = 0; i < bgra.size(); i += 4) {
                    rgba[i + 0] = bgra[i + 2];
                    rgba[i + 1] = bgra[i + 1];
                    rgba[i + 2] = bgra[i + 0];
                    rgba[i + 3] = bgra[i + 3];
                    opaque_alpha = opaque_alpha || bgra[i + 3] != 0;
                }
                // Some icon frames come back with a zeroed alpha channel; keep the
                // artwork visible instead of producing an invisible bitmap.
                if (!opaque_alpha) {
                    for (std::size_t i = 3; i < rgba.size(); i += 4) {
                        rgba[i] = 255;
                    }
                }
                result = ImageBuffer::from_rgba8(static_cast<uint32_t>(width),
                                                 static_cast<uint32_t>(height), rgba.data());
            }
        }
        if (info.hbmColor) DeleteObject(info.hbmColor);
        if (info.hbmMask) DeleteObject(info.hbmMask);
    }
    DestroyIcon(handle);
    return result;
}

// Cached decode of the application icon (0 = header logo, 1 = title bar).
std::shared_ptr<ImageBuffer> icon_at(int slot, int size) {
    static std::shared_ptr<ImageBuffer> cache[2];
    if (!cache[slot]) {
        cache[slot] = decode_icon(size);
    }
    return cache[slot];
}

// ------------------------------------------------------------ icons (Lucide)

constexpr const char* kIconChip =
    "M7 2v2M12 2v2M17 2v2M7 20v2M12 20v2M17 20v2M2 7h2M2 12h2M2 17h2M20 7h2M20 12h2M20 17h2"
    "M4 4h16v16H4zM9 9h6v6H9z";
constexpr const char* kIconChevronDown = "m6 9 6 6 6-6";
constexpr const char* kIconRefresh = "M21 12a9 9 0 1 1-9-9c2.52 0 4.93 1 6.74 2.74L21 8M21 3v5h-5";
constexpr const char* kIconSearch = "m21 21-4.34-4.34M17 10a7 7 0 1 1-14 0 7 7 0 0 1 14 0Z";
constexpr const char* kIconCopy =
    "M10 8h10a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H10a2 2 0 0 1-2-2V10a2 2 0 0 1 2-2Z"
    "M4 16c-1.1 0-2-.9-2-2V4c0-1.1.9-2 2-2h10c1.1 0 2 .9 2 2";
constexpr const char* kIconSend = "M22 2 11 13M22 2 15 22l-4-9-9-4Z";
constexpr const char* kIconDownload = "M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4M7 10l5 5 5-5M12 15V3";
constexpr const char* kIconTrash =
    "M3 6h18M8 6V4a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2M19 6v14a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V6"
    "M10 11v6M14 11v6";
constexpr const char* kIconSave =
    "M15.2 3a2 2 0 0 1 1.4.6l3.8 3.8a2 2 0 0 1 .6 1.4V19a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2Z"
    "M17 21v-8H7v8M7 3v5h8";
constexpr const char* kIconMoon = "M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z";
constexpr const char* kIconSun =
    "M16 12a4 4 0 1 1-8 0 4 4 0 0 1 8 0ZM12 2v2M12 20v2M4.22 4.22l1.42 1.42M18.36 18.36l1.42 1.42"
    "M2 12h2M20 12h2M4.22 19.78l1.42-1.42M18.36 5.64l1.42-1.42";

WidgetPtr icon(const char* path, float size, const Color& tint) {
    return Svg(path)
        .viewbox_size(24.0f)
        .fill(false)
        .stroke_width(1.5f)
        .size(size)
        .tint(tint);
}

// ------------------------------------------------------------------ helpers

// Display text is a TextBlock, not a Text: only TextBlock can be selected and
// copied with the mouse (Text has no selection support).
WidgetPtr label(const std::string& text, float size, const Color& color) {
    return TextBlock(text)
        .font_size(size)
        .color(color)
        .max_lines(1)
        .overflow(TextOverflow::Ellipsis)
        .is_text_selection_enabled(true);
}

// Control captions (button labels) are not selectable: a caret inside a button
// would take focus on press and fight the press/drag gesture.
WidgetPtr caption(const std::string& text, float size, const Color& color) {
    return Text(text).font_size(size).color(color);
}

WidgetPtr card(WidgetPtr child, const Palette& p, float height = -1.0f) {
    Box box{std::move(child)};
    box.background_color(p.card).border(p.border, 1.0f).corner_radius(12.0f).padding(kCardPadding);
    if (height > 0.0f) {
        box.height(height);
    }
    return box;
}

WidgetPtr card_header(WidgetPtr title, WidgetPtr trailing) {
    return HStack{std::move(title), Spacer(), std::move(trailing)}
        .spacing(kInnerGap)
        .align_items(AlignItems::Center);
}

WidgetPtr section_title(const std::string& text, const Palette& p) {
    return label(text, 20.0f, p.text);
}

TextBlock mono_value(const Palette& p) {
    TextBlock text("");
    text.font_family(kMono)
        .font_size(12.0f)
        .color(p.text)
        .max_lines(1)
        .overflow(TextOverflow::Ellipsis)
        .is_text_selection_enabled(true);
    return text;
}

// Grid values may need a second line: the English "Report Lengths" caption plus
// its value does not fit one 261 px cell, Chinese always does.
TextBlock grid_value(const Palette& p) {
    TextBlock text("");
    text.font_family(kMono)
        .font_size(12.0f)
        .color(p.text)
        .max_lines(2)
        .overflow(TextOverflow::Wrap)
        .is_text_selection_enabled(true);
    return text;
}

// One cell of the device detail grid. The label column is 56 px wide in the
// mockup (four Chinese characters); English labels need more room, otherwise
// "Manufacturer" collapses to "Manufa...".
WidgetPtr detail_cell(const std::string& name, Property<std::string>& value, float label_width,
                      const Palette& p) {
    return HStack{
        Box{label(name, 12.0f, p.muted)}.width(label_width),
        Flexible{grid_value(p).bind(&RenderTextBlock::set_text, value)}.flex_grow(1.0f),
    }
        .spacing(8.0f)
        .align_items(AlignItems::Center);
}

void copy_to_clipboard(const std::string& utf8) {
    if (utf8.empty()) {
        return;
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (length <= 0) {
        return;
    }
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, wide.data(), length);
    if (!OpenClipboard(nullptr)) {
        return;
    }
    EmptyClipboard();
    const SIZE_T bytes = wide.size() * sizeof(wchar_t);
    if (const HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void* dst = GlobalLock(mem)) {
            std::memcpy(dst, wide.data(), bytes);
            GlobalUnlock(mem);
            SetClipboardData(CF_UNICODETEXT, mem);
        }
    }
    CloseClipboard();
}


// The built-in Button svg_path slot fills the path instead of stroking it, so
// Lucide outlines come out as solid blobs. Give the button a child instead and
// draw the icon with the Svg widget, which supports stroked paths.
WidgetPtr action_button(const char* icon_path, const std::string& text, const Palette& p,
                        bool accent, float height, Fn<void()> on_click) {
    // The stock button variants carry their own hover tints (a pale #F9F9F9 for
    // the standard fill), so every state is spelled out from the design tokens.
    const Color fill = accent ? p.primary : p.card;
    const Color ink = accent ? p.on_primary : p.text;
    const Color hover = accent ? p.primary_hover : p.inset;
    const Color pressed = accent
        ? (p.dark ? mix(fill, hover, 0.5f) : mix(hover, Color{0.0f, 0.0f, 0.0f, 1.0f}, 0.12f))
        : mix(p.inset, p.border, 0.45f);

    Button button;
    button.child(HStack{icon(icon_path, 14.0f, ink), caption(text, 12.0f, ink)}
                     .spacing(8.0f)
                     .align_items(AlignItems::Center))
        .variant(ButtonVariant::Standard)
        .height(height)
        .corner_radius(8.0f)
        .font_size(12.0f)
        .background_color(fill)
        .hover_color(hover)
        .active_color(pressed)
        .text_color(ink)
        .on_click(std::move(on_click));
    if (!accent) {
        button.border_color(p.border).border_width(1.0f);
    }
    return button;
}

// ------------------------------------------------------------- transfer logs

// The stock virtual list style paints a card surface with a 6 px radius; the log
// wants the inset tone and the 8 px radius of the design's text box.
class LogListStyle : public FluentVirtualListStyle {
public:
    LogListStyle(Color fill, Color stroke) : fill_(fill), stroke_(stroke) {}

    void paint_container(PaintContext& ctx, const Rect& bounds, const VirtualListStyleConfig&,
                         const Theme&) override {
        ctx.draw_rect(bounds, fill_, 8.0f, 0.0f);
        ctx.draw_rect(bounds, stroke_, 8.0f, 1.0f);
    }

    [[nodiscard]] float row_left_inset() const noexcept override { return 12.0f; }
    // Leaves room for the overlay scrollbar of the list.
    [[nodiscard]] float row_horizontal_reserve() const noexcept override { return 24.0f; }

private:
    Color fill_;
    Color stroke_;
};

// One row of a log: timestamp, payload, byte count. Built on demand by the
// virtual list, so only the visible rows exist as widgets.
WidgetPtr log_row(std::size_t index, const TransferEntry& entry, const Palette& p) {
    (void)index;
    WidgetPtr hex = TextBlock(entry.hex)
                        .font_family(kMono)
                        .font_size(12.0f)
                        .color(p.text)
                        .max_lines(1)
                        .overflow(TextOverflow::Ellipsis)
                        .is_text_selection_enabled(true);
    return Box{HStack{
                   Box{label(entry.time, 11.0f, p.muted)}.width(76.0f),
                   Flexible{std::move(hex)}.flex_shrink(1.0f),
                   Spacer(),
                   label(std::to_string(entry.bytes) + " B", 11.0f, p.muted),
               }
                   .spacing(10.0f)
                   .align_items(AlignItems::Center)}
        .alignment(Alignment::center())
        .padding(0.0f, 10.0f);
}

// Log area of one direction. An empty log is just the empty inset box; the list
// is bound to the observable list, so appends redraw only their own row.
WidgetPtr log_panel(ObservableList<TransferEntry>& log, float height, const Palette& p) {
    const Palette colours = p;
    return VirtualList{}
        .item_height(kLogRowHeight)
        .height(height)
        .overscan(4)
        .feather(false)
        .rubber_band(false)
        .style(LogListStyle{colours.inset, colours.border})
        .bind_items(log, [colours](std::size_t index, const TransferEntry& entry) {
            return log_row(index, entry, colours);
        });
}

// One "label / value" line inside the update dialog.
WidgetPtr dialog_row(const std::string& name, const std::string& value, const Color& value_color,
                     const Palette& p) {
    return HStack{
        Box{label(name, 12.0f, p.muted)}.width(112.0f),
        Flexible{label(value, 12.0f, value_color)}.flex_shrink(1.0f),
    }
        .spacing(8.0f)
        .align_items(AlignItems::Center);
}

} // namespace

std::shared_ptr<ImageBuffer> app_icon() {
    return icon_at(0, 128);
}

ktui::Theme theme(bool dark) {
    ktui::Theme result = dark ? ktui::Theme::dark() : ktui::Theme::light();
    const Palette p = palette(dark);
    ColorPalette& c = result.colors;

    c.background = p.page;
    c.surface = p.card;
    c.surface_variant = p.inset;
    c.border = p.border;
    c.border_subtle = p.border;

    c.primary = p.primary;
    c.primary_hover = p.primary_hover;
    c.primary_active = p.primary_hover;
    c.on_primary = p.on_primary;

    c.text_primary = p.text;
    c.text_secondary = p.muted;
    c.text_muted = p.muted;

    c.success = p.success;
    c.warning = p.warning;
    c.error = p.danger;
    c.info = p.info;

    c.focus_ring = p.primary;

    // Stock controls: inputs and pickers sit on the card surface, hovering
    // tints them with the inset tone of the design.
    c.control_fill_default = p.card;
    c.control_fill_secondary = p.inset;
    c.control_fill_tertiary = p.inset;
    c.control_fill_input_active = p.card;
    c.control_stroke_default = p.border;
    c.control_stroke_bottom = p.border;
    c.card_surface = p.card;
    c.card_stroke = p.border;
    c.subtle_fill_secondary = p.inset;
    c.subtle_fill_tertiary = p.inset;
    c.divider_stroke = p.border;
    c.flyout_surface = p.card;
    c.flyout_stroke = p.border;
    c.hover_overlay = dark ? Color{1.0f, 1.0f, 1.0f, 0.06f} : Color{0.0f, 0.0f, 0.0f, 0.05f};
    c.active_overlay = dark ? Color{1.0f, 1.0f, 1.0f, 0.04f} : Color{0.0f, 0.0f, 0.0f, 0.08f};

    return result;
}

WidgetPtr build(App& app) {
    const i18n::Strings& s = app.strings();
    const Palette p = palette(Application::instance().current_theme().is_dark);

    // ---------------------------------------------------------------- header
    // Compact title block: the header is chrome above the cards, so the page
    // spends its height on the device and transfer content instead.
    std::vector<WidgetPtr> header{
        // The application icon itself, straight from the .ico resource.
        app_icon() ? WidgetPtr(Image(app_icon())
                                   .width(30.0f)
                                   .height(30.0f)
                                   .stretch(ImageStretch::Uniform))
                   : WidgetPtr(Box{icon(kIconChip, 14.0f, p.on_primary)}
                                   .alignment(Alignment::center())
                                   .size(30.0f, 30.0f)
                                   .corner_radius(7.0f)
                                   .background_color(p.primary)),
        VStack{
            label(s.app_title, 20.0f, p.text),
            label(s.app_subtitle, 12.0f, p.muted),
        }
            .spacing(2.0f)
            .align_items(AlignItems::FlexStart),
        Spacer(),
        // Connection pill: dot + state on a rounded card-coloured capsule.
        Box{HStack{
                Box{}.size(6.0f, 6.0f).corner_radius(3.0f).background_color(
                    app.status_color.get()),
                TextBlock("")
                    .font_size(12.0f)
                    .color(p.text)
                    .max_lines(1)
                    .is_text_selection_enabled(true)
                    .bind(&RenderTextBlock::set_text, app.status_text),
            }
                .spacing(8.0f)
                .align_items(AlignItems::Center)}
            .alignment(Alignment::center())
            .height(36.0f)
            .corner_radius(18.0f)
            .background_color(p.card)
            .border(p.border, 1.0f)
            .padding(0.0f, 12.0f),
        ComboBox([]() {
            std::vector<ComboBoxItem> entries;
            entries.emplace_back("简体中文");
            entries.emplace_back("English");
            return entries;
        }())
            .selected_index(app.chinese() ? 0 : 1)
            .width(128.0f)
            .height(36.0f)
            .font_size(12.0f)
            .on_change([&app](int index, const std::string&) { app.set_language(index == 0); }),
        // Sun in dark mode, moon in light: the glyph shows what the click gives.
        Box{icon(p.dark ? kIconSun : kIconMoon, 16.0f, p.muted)}
            .alignment(Alignment::center())
            .size(32.0f, 32.0f)
            .corner_radius(8.0f)
            .background_color(p.card)
            .border(p.border, 1.0f)
            .on_click([&app] { app.toggle_theme(); }),
    };

    WidgetPtr header_bar =
        Box{HStack(std::move(header)).spacing(kInnerGap).align_items(AlignItems::Center)}
            .padding(kHeaderPadding);

    // ------------------------------------------------------------ device bar
    std::vector<ComboBoxItem> items;
    items.reserve(app.device_labels().size());
    for (const std::string& text : app.device_labels()) {
        items.emplace_back(text);
    }

    WidgetPtr vid_pair = HStack{
        label("VID", 12.0f, p.muted),
        Box{TextBox()
                .text(app.vid_input.get())
                .font_size(12.0f)
                .height(22.0f)
                .corner_radius(4.0f)
                .background_color(p.inset)
                .border_color(Color::transparent())
                .text_color(p.text)
                .on_change([&app](const std::string& value) { app.vid_input.set(value); })}
            .width(67.0f),
    }
                            .spacing(8.0f)
                            .align_items(AlignItems::Center);

    WidgetPtr pid_pair = HStack{
        label("PID", 12.0f, p.muted),
        Box{TextBox()
                .text(app.pid_input.get())
                .font_size(12.0f)
                .height(22.0f)
                .corner_radius(4.0f)
                .background_color(p.inset)
                .border_color(Color::transparent())
                .text_color(p.text)
                .on_change([&app](const std::string& value) { app.pid_input.set(value); })}
            .width(67.0f),
    }
                            .spacing(8.0f)
                            .align_items(AlignItems::Center);

    WidgetPtr device_card = card(
        HStack{
            ComboBox(std::move(items))
                .selected_index(app.selected_row())
                .placeholder(s.select_device)
                .width(260.0f)
                .height(36.0f)
                .font_size(12.0f)
                .on_change([&app](int index, const std::string&) { app.select_row(index); }),
            action_button(kIconRefresh, s.reload, p, false, 36.0f,
                          [&app] { app.refresh(false); }),
            std::move(vid_pair),
            std::move(pid_pair),
            Spacer(),
            action_button(kIconSearch, s.find_device, p, true, 40.0f,
                          [&app] { app.refresh(true); }),
        }
            .spacing(kRowGap)
            .align_items(AlignItems::Center),
        p);

    // ----------------------------------------------------------- device info
    // Spacer, not flex_grow: inside a horizontal stack only the spacer primitive
    // claims the leftover width, so it fills the row and pins the copy button to
    // the right edge (the Flexible above only shrinks). The Box alignment centres
    // the row on the 40 px strip.
    WidgetPtr path_strip = Box{
        HStack{
            label(s.device_path, 12.0f, p.muted),
            Flexible{mono_value(p).bind(&RenderTextBlock::set_text, app.path_text)}
                .flex_shrink(1.0f),
            Spacer(),
            Box{icon(kIconCopy, 12.0f, p.muted)}
                .alignment(Alignment::center())
                .size(24.0f, 24.0f)
                .corner_radius(4.0f)
                .on_click([&app] { copy_to_clipboard(app.path_text.get()); }),
        }
            .spacing(12.0f)
            .align_items(AlignItems::Center)}
                              .alignment(Alignment::center())
                              .height(40.0f)
                              .corner_radius(8.0f)
                              .background_color(p.inset)
                              .padding(0.0f, 12.0f);

    const float label_width = app.chinese() ? 56.0f : 96.0f;
    std::vector<WidgetPtr> cells;
    cells.reserve(11);
    cells.push_back(detail_cell("VID", app.vid_hex, label_width, p));
    cells.push_back(detail_cell("PID", app.pid_hex, label_width, p));
    cells.push_back(detail_cell(s.product, app.product_text, label_width, p));
    cells.push_back(detail_cell(s.manufacturer, app.manufacturer_text, label_width, p));
    cells.push_back(detail_cell(s.release, app.release_text, label_width, p));
    cells.push_back(detail_cell(s.interface_number, app.interface_text, label_width, p));
    cells.push_back(detail_cell(s.version, app.version_text, label_width, p));
    cells.push_back(detail_cell(s.usage, app.usage_text, label_width, p));
    cells.push_back(detail_cell(s.usage_page, app.usage_page_text, label_width, p));
    cells.push_back(detail_cell(s.report_lengths, app.report_lengths_text, label_width, p));
    cells.push_back(detail_cell(s.serial_number, app.serial_text, label_width, p));

    WidgetPtr info_card = card(
        VStack{
            card_header(section_title(s.device_info, p),
                        TextBlock("")
                            .font_size(11.0f)
                            .color(p.muted)
                            .max_lines(1)
                            .is_text_selection_enabled(true)
                            .bind(&RenderTextBlock::set_text, app.refreshed_text)),
            std::move(path_strip),
            Divider().thickness(1.0f).color(p.border),
            Grid(std::move(cells))
                .columns(4)
                .column_spacing(kGridColumnGap)
                .row_spacing(kGridRowGap),
        }
            .spacing(kInnerGap)
            .align_items(AlignItems::Stretch),
        p);

    // --------------------------------------------------------- data transfer
    WidgetPtr send_column = VStack{
        HStack{label(s.send, 14.0f, p.text), Spacer(), label(s.send_hint, 12.0f, p.muted)}
            .spacing(12.0f)
            .align_items(AlignItems::Center),
        // The text area reports its content height to the parent stack, so it is
        // wrapped in a box of the target height to keep the page arithmetic exact.
        Box{TextArea()
                .placeholder(s.send_placeholder)
                .height(kSendInputHeight)
                .bind_two_way(app.write_buffer)
                .on_change([&app](const std::string& value) { app.note_write_buffer(value); })}
            .height(kSendInputHeight),
        HStack{
            TextBlock("")
                .font_family(kMono)
                .font_size(11.0f)
                .color(p.muted)
                .max_lines(1)
                .is_text_selection_enabled(true)
                .bind(&RenderTextBlock::set_text, app.send_size_text),
            Spacer(),
            action_button(kIconSend, s.send, p, true, 36.0f, [&app] { app.send_hex(); }),
        }
            .spacing(12.0f)
            .align_items(AlignItems::Center),
        // Every report that reached the endpoint, newest first, with its time.
        log_panel(app.sent_log(), kSendLogHeight, p),
    }
                               .spacing(kTransferGap)
                               .align_items(AlignItems::Stretch);

    WidgetPtr receive_column = VStack{
        HStack{label(s.receive, 14.0f, p.text), Spacer()}
            .spacing(12.0f)
            .align_items(AlignItems::Center),
        // Newest first: a virtualized list does not follow its tail on its own,
        // so the newest report has to land at the top to stay visible.
        log_panel(app.received_log(), kReceiveLogHeight, p),
        HStack{
            Checkbox(s.auto_read)
                .font_size(12.0f)
                .text_color(p.text)
                .background_color(p.card)
                .border_color(p.border)
                .corner_radius(4.0f)
                .checked_background_color(p.primary)
                .check_mark_color(p.on_primary)
                .bind_two_way(app.auto_read)
                .on_change([&app](bool checked) { app.set_auto_read(checked); }),
            Spacer(),
            // Clear sits immediately left of Read: wiping the log and grabbing
            // one more report are the two things done from the same corner.
            action_button(kIconTrash, s.clear, p, false, 36.0f,
                          [&app] { app.clear_read(); }),
            action_button(kIconDownload, s.read, p, false, 36.0f,
                          [&app] { app.read_once(); }),
        }
            .spacing(12.0f)
            .align_items(AlignItems::Center),
    }
                                  .spacing(kTransferGap)
                                  .align_items(AlignItems::Stretch);

    // Save sits next to the card title: it exports both logs, so it belongs to
    // the card rather than to one of the two columns.
    WidgetPtr transfer_card = card(
        VStack{
            card_header(section_title(s.data_transfer, p),
                        HStack{
                            TextBlock("")
                                .font_size(11.0f)
                                .color(p.muted)
                                .max_lines(1)
                                .is_text_selection_enabled(true)
                                .bind(&RenderTextBlock::set_text, app.transfer_summary),
                            action_button(kIconSave, s.save, p, false, 28.0f,
                                          [&app] { app.save_transfer_log(); }),
                        }
                            .spacing(12.0f)
                            .align_items(AlignItems::Center)),
            HStack{
                Flexible{std::move(send_column)}.flex_grow(1.0f),
                Divider().vertical(true).thickness(1.0f).color(p.border),
                Flexible{std::move(receive_column)}.flex_grow(1.0f),
            }
                .spacing(kRowGap)
                .align_items(AlignItems::Stretch),
        }
            .spacing(kInnerGap)
            .align_items(AlignItems::Stretch),
        p, kTransferCardHeight);

    // ------------------------------------------------------------ status bar
    WidgetPtr status_bar = HStack{
        Box{}.size(5.0f, 5.0f).corner_radius(2.5f).background_color(app.status_color.get()),
        TextBlock("")
            .font_size(11.0f)
            .color(p.muted)
            .max_lines(1)
            .overflow(TextOverflow::Ellipsis)
            .is_text_selection_enabled(true)
            .bind(&RenderTextBlock::set_text, app.status_detail),
        Spacer(),
        // Update check sits left of the version label it talks about.
        Box{HStack{icon(kIconRefresh, 11.0f, p.primary),
                   caption(app.update_check_running() ? s.update_checking : s.check_update, 11.0f,
                           p.primary)}
                .spacing(6.0f)
                .align_items(AlignItems::Center)}
            .alignment(Alignment::center())
            .corner_radius(4.0f)
            .padding(0.0f, 6.0f)
            .on_click([&app] { app.check_for_update(); }),
        label(s.version_label, 11.0f, p.muted),
    }
                              .spacing(8.0f)
                              .align_items(AlignItems::Center);

    // -------------------------------------------------------------- assembly
    // Notices are toasts floating over this page (App::notify), so nothing here
    // grows or shrinks when a write, a read or a save reports something.
    std::vector<WidgetPtr> body;
    body.reserve(5);
    body.push_back(std::move(header_bar));
    body.push_back(std::move(device_card));
    body.push_back(std::move(info_card));
    body.push_back(std::move(transfer_card));
    body.push_back(std::move(status_bar));

    // Page padding goes through the Padding layout box: a stack's own padding
    // adds to a tight constraint instead of deflating it.
    // The window backdrop is Mica, so the page colour has to be painted by the
    // view itself to match the flat surface of the design document.
    // No scroll view: the payload boxes are sized from the client height, so the
    // page ends exactly at the bottom edge at every size the window allows (the
    // minimum height is chosen so the payload never drops below its floor).
    return Box{Padding{VStack(std::move(body))
                           .spacing(kCardGap)
                           .align_items(AlignItems::Stretch)}
                   .padding(kPagePadding)}
        .background_color(p.page);
}

WidgetPtr update_dialog_content(App& app, const std::string& current, const std::string& latest,
                                bool check_ok, const std::string& error) {
    const i18n::Strings& s = app.strings();
    const Palette p = palette(Application::instance().current_theme().is_dark);

    const bool newer = check_ok && update_check::is_newer(latest, current);

    std::string verdict;
    Color verdict_color = p.success;
    if (!check_ok) {
        verdict = error.empty() ? std::string(s.update_failed)
                                : std::string(s.update_failed) + ": " + error;
        verdict_color = p.danger;
    } else if (newer) {
        verdict = s.update_available;
        verdict_color = p.primary;
    } else {
        verdict = s.update_is_latest;
        verdict_color = p.success;
    }

    const std::string shown_latest = check_ok ? "v" + latest : std::string(s.no_device);

    return VStack{
        dialog_row(s.current_version, "v" + current, p.text, p),
        dialog_row(s.latest_version, shown_latest, p.text, p),
        Divider().thickness(1.0f).color(p.border),
        // Wrapped: a network error message can be longer than the dialog.
        TextBlock(verdict)
            .font_size(12.0f)
            .color(verdict_color)
            .overflow(TextOverflow::Wrap)
            .is_text_selection_enabled(true),
    }
        .spacing(kInnerGap)
        .align_items(AlignItems::Stretch);
}

} // namespace ui
