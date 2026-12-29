#include <nandina/app/nan_application.hpp>
#include <nandina/widget/controls.hpp>

#include <string>
#include <utility>

namespace {
    using namespace nandina;
    using widget::authoring::fill;

    auto build_layout(const widget::BuildContext& ui) -> widget::View {
        // 徽标按内容取宽，标题只占 Row 扣除徽标和间距后的剩余空间。
        const auto title = ui.make<widget::Label>("Layout explorer")
                               .typography_role(theme::TypographyRole::heading)
                               .text_wrap(text::TextWrap::wrap);
        const auto header = ui.row(ui.expanded(title), ui.make<widget::Badge>("05"))
                                .width(fill)
                                .gap(12)
                                .cross_alignment(widget::LayoutAlignment::center);

        const auto instructions =
            ui.make<widget::Label>("Resize the window, then pick a layout to explore.")
                .width(fill)
                .text_wrap(text::TextWrap::wrap);

        // 让按钮更新同一段说明。窗口变窄时，Wrap 会把放不下的按钮移到下一行。
        auto& tip = ui.signal<std::string>("Try narrowing the window until a button moves down.");
        const auto explain = [&ui, &tip](std::string label, std::string message) {
            return ui.make<widget::Button>(std::move(label))
                .treatment(theme::ButtonTreatment::outlined)
                .on_click([&tip, message = std::move(message)] { tip.set(message); });
        };
        const auto actions = ui.wrap()
            .width(fill)
            .gap(8)
            .configure([](widget::Wrap& wrap) { wrap.set_run_gap(8); })
            .children(
                explain("Row + Expanded", "The badge keeps its width. The title gets the rest."),
                explain("Column", "Column stacks the heading, instructions, buttons and this note."),
                explain("Wrap", "Wrap moves a button to the next line when it no longer fits.")
            );
        const auto note = ui.make<widget::Label>()
                              .bind_text(tip)
                              .width(fill)
                              .text_wrap(text::TextWrap::wrap);

        // 宽窗口限制阅读宽度，窄窗口保留边距，窗口高度不足时允许纵向滚动。
        const auto content = ui.column(header, instructions, actions, note)
                                 .gap(16)
                                 .width(fill)
                                 .max_width(520);
        return ui.scroll_view(ui.padding(foundation::NanInsets::all(24), ui.center(content)))
            .build();
    }
}

auto main() -> int {
    return nandina::app::run(
        nandina::app::RunConfig{
            .id = "com.nandina.getting_started.responsive_layout",
            .window = {.title = "05_responsive_layout", .width = 640, .height = 360},
        },
        build_layout
    );
}
