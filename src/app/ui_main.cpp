#include "app/ui.h"

#include "app/app.h"

#include <string>
#include <utility>
#include <vector>

using namespace ktui;

namespace ui {
namespace {

WidgetPtr card(WidgetPtr child) {
    return Box{std::move(child)}.theme_card(true).corner_radius(8.0f).padding(14.0f, 16.0f);
}

// Label above the value, both bound to a property of the app state.
WidgetPtr info_cell(const std::string& label, const Color& label_color,
                    Property<std::string>& value) {
    return VStack{
               Text(label).font_size(11.0f).color(label_color),
               Text("").font_size(13.0f).bind(&RenderText::set_text, value),
           }
        .spacing(1.0f)
        .align_items(AlignItems::FlexStart);
}

WidgetPtr section_title(const std::string& text, const Color& color) {
    return Text(text).font_size(14.0f).font_weight(FontWeight::SemiBold).color(color);
}

WidgetPtr caption(const std::string& text, const Color& color) {
    return Text(text).font_size(12.0f).color(color);
}

} // namespace

WidgetPtr build(App& app) {
    const i18n::Strings& s = app.strings();
    const ColorPalette& colors = Application::instance().current_theme().colors;

    // ---------------------------------------------------------------- header
    std::vector<WidgetPtr> header{
        Box{
            Center{
                Text("HID")
                    .font_size(12.0f)
                    .font_weight(FontWeight::Bold)
                    .color(colors.on_primary),
            },
        }
            .size(38.0f, 38.0f)
            .corner_radius(10.0f)
            .background_color(colors.primary),
        VStack{
            Text(s.app_title).font_size(20.0f).font_weight(FontWeight::SemiBold).color(
                colors.text_primary),
            caption(s.app_subtitle, colors.text_secondary),
        }
            .spacing(2.0f)
            .align_items(AlignItems::FlexStart),
        Spacer(),
        HStack{
            Text("\u25CF")
                .font_size(10.0f)
                .bind(&RenderText::set_color, app.status_color),
            Text("").font_size(12.0f).color(colors.text_secondary).bind(
                &RenderText::set_text, app.status_text),
        }
            .spacing(5.0f)
            .align_items(AlignItems::Center),
        Button(s.language_button)
            .variant(ButtonVariant::Subtle)
            .height(30.0f)
            .corner_radius(6.0f)
            .on_click([&app] { app.toggle_language(); }),
        Button(app.chinese() ? "\u263C" : "\u263E")
            .variant(ButtonVariant::Subtle)
            .height(30.0f)
            .corner_radius(6.0f)
            .on_click([&app] { app.toggle_theme(); }),
    };

    // -------------------------------------------------------- device picker
    std::vector<ComboBoxItem> items;
    items.reserve(app.device_labels().size());
    for (const std::string& label : app.device_labels()) {
        items.emplace_back(label);
    }

    WidgetPtr picker = card(VStack{
        HStack{
            ComboBox(std::move(items))
                .selected_index(app.selected_row())
                .placeholder(s.select_device)
                .width(380.0f)
                .on_change([&app](int index, const std::string&) { app.select_row(index); }),
            Spacer(),
            Button(s.reload)
                .variant(ButtonVariant::Standard)
                .on_click([&app] { app.refresh(false); }),
        }
            .spacing(8.0f)
            .align_items(AlignItems::Center),
        HStack{
            caption("VID", colors.text_secondary),
            Box{TextBox()
                    .text(app.vid_input.get())
                    .on_change([&app](const std::string& value) { app.vid_input.set(value); })}
                .width(90.0f),
            caption("PID", colors.text_secondary),
            Box{TextBox()
                    .text(app.pid_input.get())
                    .on_change([&app](const std::string& value) { app.pid_input.set(value); })}
                .width(90.0f),
            Spacer(),
            Button(s.find_device)
                .variant(ButtonVariant::Accent)
                .on_click([&app] { app.refresh(true); }),
        }
            .spacing(8.0f)
            .align_items(AlignItems::Center),
    }
                                .spacing(10.0f)
                                .align_items(AlignItems::Stretch));

    // ----------------------------------------------------------- device info
    WidgetPtr info = card(VStack{
        section_title(s.device_info, colors.text_primary),
        VStack{
            Text(s.device_path).font_size(12.0f).color(colors.text_secondary),
            Box{
                TextBlock("")
                    .font_family("Consolas")
                    .font_size(11.5f)
                    .overflow(TextOverflow::Wrap)
                    .is_text_selection_enabled(true)
                    .bind(&RenderTextBlock::set_text, app.path_text),
            }
                .theme_card(true)
                .corner_radius(6.0f)
                .padding(4.0f, 8.0f),
        }
            .spacing(4.0f)
            .align_items(AlignItems::Stretch),
        Grid{
            info_cell("VID", colors.text_secondary, app.vid_hex),
            info_cell("PID", colors.text_secondary, app.pid_hex),
            info_cell(s.product, colors.text_secondary, app.product_text),
            info_cell(s.manufacturer, colors.text_secondary, app.manufacturer_text),
            info_cell(s.interface_number, colors.text_secondary, app.interface_text),
            info_cell(s.release, colors.text_secondary, app.release_text),
            info_cell(s.version, colors.text_secondary, app.version_text),
            info_cell(s.usage, colors.text_secondary, app.usage_text),
            info_cell(s.usage_page, colors.text_secondary, app.usage_page_text),
            info_cell(s.serial_number, colors.text_secondary, app.serial_text),
            info_cell(s.report_lengths, colors.text_secondary, app.report_lengths_text),
        }
            .columns(3)
            .column_spacing(16.0f)
            .row_spacing(10.0f),
    }
                              .spacing(10.0f)
                              .align_items(AlignItems::Stretch));

    // --------------------------------------------------------- data transfer
    WidgetPtr send_column = VStack{
        HStack{
            section_title(s.send, colors.text_primary),
            Spacer(),
            caption(s.send_hint, colors.text_muted),
        }
            .align_items(AlignItems::Center),
        TextArea()
            .placeholder(s.send_placeholder)
            .height(112.0f)
            .bind_two_way(app.write_buffer),
        HStack{
            Spacer(),
            Button(s.send)
                .variant(ButtonVariant::Accent)
                .on_click([&app] { app.send_hex(); }),
        },
    }
                               .spacing(8.0f)
                               .align_items(AlignItems::Stretch);

    WidgetPtr receive_column = VStack{
        HStack{
            section_title(s.receive, colors.text_primary),
            Spacer(),
            caption(s.read_only, colors.text_muted),
        }
            .align_items(AlignItems::Center),
        Box{
            ScrollView{
                TextBlock("")
                    .font_family("Consolas")
                    .font_size(11.5f)
                    .overflow(TextOverflow::Wrap)
                    .is_text_selection_enabled(true)
                    .bind(&RenderTextBlock::set_text, app.read_buffer),
            }
                .height(112.0f),
        }
            .theme_card(true)
            .corner_radius(6.0f)
            .padding(6.0f, 8.0f)
            .height(126.0f),
        HStack{
            Spacer(),
            Checkbox(s.auto_read)
                .bind_two_way(app.auto_read)
                .on_change([&app](bool checked) { app.set_auto_read(checked); }),
            Button(s.read)
                .variant(ButtonVariant::Standard)
                .on_click([&app] { app.read_once(); }),
        }
            .spacing(8.0f)
            .align_items(AlignItems::Center),
    }
                                  .spacing(8.0f)
                                  .align_items(AlignItems::Stretch);

    WidgetPtr transfer = card(VStack{
        section_title(s.data_transfer, colors.text_primary),
        HStack{
            Flexible{std::move(send_column)}.flex_grow(1.0f),
            Divider().vertical(true).thickness(1.0f),
            Flexible{std::move(receive_column)}.flex_grow(1.0f),
        }
            .spacing(14.0f)
            .align_items(AlignItems::Stretch),
    }
        .spacing(10.0f)
        .align_items(AlignItems::Stretch));

    // ------------------------------------------------------------- assembly
    std::vector<WidgetPtr> body;
    body.reserve(6);
    body.push_back(HStack(std::move(header)).spacing(10.0f).align_items(AlignItems::Center));
    body.push_back(std::move(picker));
    body.push_back(std::move(info));
    body.push_back(std::move(transfer));

    const std::string message = app.error.get();
    if (!message.empty()) {
        body.push_back(InfoBar(message)
                           .severity(app.error_is_warning() ? InfoBarSeverity::Warning
                                                            : InfoBarSeverity::Error)
                           .is_open(true)
                           .is_closable(true)
                           .on_close([&app] { app.clear_error(); }));
    }

    // The page padding goes through the Padding layout box: VStack's own
    // padding adds to a tight constraint instead of deflating it.
    return ScrollView{
        Padding{
            VStack(std::move(body)).spacing(12.0f).align_items(AlignItems::Stretch),
        }
            .padding(20.0f, 24.0f),
    };
}

} // namespace ui
