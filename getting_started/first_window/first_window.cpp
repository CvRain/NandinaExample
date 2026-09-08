#include <nandina/app/nan_application.hpp>
#include <nandina/widget/controls.hpp>

int main() {
  return nandina::app::run(
      nandina::app::RunConfig{.id = "com.nandina.getting_started",
                              .window =
                                  nandina::app::WindowConfig{
                                      .title = "Hello nandina",
                                      .width = 640,
                                      .height = 480,
                                  }},
      [](const nandina::widget::BuildContext &ui) {
        return ui.make<nandina::widget::Label>("NandinaUI is running");
      });
}
