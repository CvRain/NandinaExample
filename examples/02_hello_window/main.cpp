//
// Created by cvrain on 2026/12/1.
//

#include <nandina/app/nan_application.hpp>
#include <nandina/widget/controls.hpp>

#include "nandina/app/nan_window.hpp"

namespace {
    class MainPage : public nandina::app::Page<> {
    public:
        [[nodiscard]] auto build(nandina::app::PageContext &context) -> nandina::widget::View override {
            const auto &ui = context.ui();

            // using standard imperative code to describe the UI interface
            // may appear slightly more complex than DSL-style syntax, but it can sometimes be more powerful.
            const auto label = ui.make<nandina::widget::Label>().build();
            label->set_text("hello nandina window!");

            auto container = ui.center().build();
            container->set_child(label);

            return container;
        }
    };

    class AnotherMainPage : public nandina::app::Page<> {
    public:
        [[nodiscard]] auto build(nandina::app::PageContext &context) -> nandina::widget::View override {
            const auto &ui = context.ui();

            //Use more convenient DSL-style code syntax to describe UI interfaces
            return ui.center(ui.make<nandina::widget::Label>("Hello nandina")).build();
        }
    };

    class MainWindow : public nandina::app::NanWindow {
    public:
        explicit MainWindow(nandina::app::NanApplication &app,
                            const nandina::app::WindowConfig &config)
            : nandina::app::NanWindow(app, config) {
        }

    protected:
        void on_setup() override {
            const auto routers = nandina::app::Routes{
                nandina::app::route<MainPage>(nandina::app::RouteOptions{
                    .address = "example::main_page",
                    .title = "main page"
                })
            };

            auto &router = this->use_router(routers);
            const auto _ = router.start<MainPage>();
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
    MainWindow main_window{application, window_config};

    application.run(main_window);
}
