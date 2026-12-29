#include "counter.hpp"

#include <nandina/app/nan_application.hpp>
#include <nandina/foundation/nan_logger.hpp>

auto main() -> int {
    using namespace nandina;
    using widget::authoring::fill;
    return app::run(
        app::RunConfig{
            .id = "com.nandina.getting_started.signal_counter",
            .window = {
                .title = "06_signal_counter",
                .width = 432,
                .height = 208,
                .background = {},
                .viewport = {},
            },
        },
        [](const widget::BuildContext& ui) {
            const auto counter = signal_counter::make_controls(ui, [](int count, int step) {
                log::info("Counter: count={}, step={}", count, step);
            });
            const auto instructions = ui.make<widget::Label>("Switch between steps of 1 and 5.")
                                          .width(fill)
                                          .text_wrap(text::TextWrap::wrap);
            const auto actions = ui.wrap()
                                     .width(fill)
                                     .gap(8)
                                     .configure([](widget::Wrap& wrap) { wrap.set_run_gap(8); })
                                     .children(counter.add, counter.switch_step, counter.reset);
            const auto content = ui.column(counter.readout, counter.progress, instructions, actions)
                                     .width(fill)
                                     .max_width(360)
                                     .gap(16);
            return ui.scroll_view(ui.padding(foundation::NanInsets::all(24), ui.center(content)))
                .build();
        }
    );
}
