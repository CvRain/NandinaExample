#include <nandina/app/nan_application.hpp>
#include <nandina/foundation/nan_logger.hpp>
#include <nandina/widget/controls.hpp>

using namespace nandina;

int main() {
    return app::run(
        app::RunConfig{
            .id = "com.nandina.getting_started",
            .window = app::WindowConfig{
                .title = "Button interaction",
                .width = 640,
                .height = 480,
            },
        },
        [](const widget::BuildContext& ui) {
          return ui.center()
              .child(
                  ui.make<widget::Button>("Click me")
                      .tone(theme::ButtonTone::primary)
                      .treatment(theme::ButtonTreatment::outlined)
                      .configure([](widget::Button& button) {
                        button.set_button_size(theme::ButtonSize::small);
                      })
                      .on_click([] { log::info("button clicked"); })
                      .on_press([] { log::info("pressed"); })
                      .on_release([] { log::info("released"); })
                      .on_cancel([] { log::info("cancelled"); })
                      .on_hover_changed([](bool hovered) {
                        log::info("{}", hovered ? "pointer entered" : "pointer left");
                      })
                      .on_focus_changed([](bool focused) {
                        log::info("{}", focused ? "focused" : "unfocused");
                      }))
              .build();
        });
}