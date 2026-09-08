#include <nandina/app/nan_application.hpp>
#include <nandina/widget/controls.hpp>

using namespace nandina;

auto main() -> int {
    return app::run(
        app::RunConfig {
            .id = "org.nandina.examples.empty-window",
            .window = app::WindowConfig {
                .title = "NandinaUI Empty Window",
                .width = 640,
                .height = 420,
            },
        },
        [](widget::BuildContext& ui) {
            return ui.make<widget::Label>("NandinaUI is running");
        }
    );
}
