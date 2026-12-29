//
// Created by cvrain on 2026/12/1.
//

#include <nandina/app/nan_application.hpp>
#include <nandina/widget/controls.hpp>

namespace {
    class MainPage : public nandina::app::Page<> {
    public:
        [[nodiscard]] auto build(nandina::app::PageContext &context) -> nandina::widget::View override {
            const auto &ui = context.ui();

            //Use more convenient DSL-style code syntax to describe UI interfaces
            return ui.center(ui.make<nandina::widget::Label>("Hello nandina")).build();
        }
    };
}

auto main() -> int {
    const nandina::app::WindowConfig window_config{
        .title = "01_hello_nandina",
        .width = 640,
        .height = 480
    };

    nandina::app::NanApplication application{};
    return application.run_page<MainPage>(window_config);
}
