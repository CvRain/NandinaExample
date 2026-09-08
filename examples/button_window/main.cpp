#include <nandina/app/nan_application.hpp>
#include <nandina/widget/controls.hpp>

using namespace nandina;

auto main() -> int {
    return app::run(
        app::RunConfig {
            .id = "org.nandina.examples.button-window",
            .window = app::WindowConfig {
                .title = "NandinaUI Button Window",
                .width = 640,
                .height = 420,
            },
        },
        [](widget::BuildContext& ui) {
            auto& message = ui.signal<std::string>("Press the button");
            auto button = ui.make<widget::Button>("Click me").on_click([&message] {
                message.set("Button clicked");
            });
            return ui.column()
                .gap(20.0F)
                .cross_alignment(widget::LayoutAlignment::center)
                .children(ui.make<widget::Label>(message), button)
                .build();
        }
    );
}
