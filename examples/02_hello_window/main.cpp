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
            label->set_text("Hello this is a window");
            label->set_font_size(20);

            const auto button = ui.make<nandina::widget::Button>().build();
            button->set_text("just a button");
            button->set_font_size(14);

            const auto layout = ui.column().build();
            layout->set_cross_alignment(nandina::widget::LayoutAlignment::center);
            layout->set_gap(10);
            layout->add_child(label);
            layout->add_child(button);

            auto main_container = ui.center().build();
            main_container->set_child(layout);

            return main_container;
        }
    };

    class AnotherMainPage : public nandina::app::Page<> {
    public:
        [[nodiscard]] auto build(nandina::app::PageContext &context) -> nandina::widget::View override {
            const auto &ui = context.ui();

            //Use more convenient DSL-style code syntax to describe UI interfaces

            const auto label = ui.make<nandina::widget::Label>()
                    .text("Hello this is another page")
                    .font_size(20);

            const auto button = ui.make<nandina::widget::Button>("one button")
                    .font_size(14);

            const auto layout = ui.column(label, button)
                    .cross_alignment(nandina::widget::LayoutAlignment::center)
                    .gap(10);

            return ui.center(layout).build();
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
            const auto main_router = nandina::app::RouteOptions{
                .address = "hello_window::main",
                .title = "main page"
            };

            auto routers = nandina::app::Routes{};
            routers.add<MainPage>(main_router);

            const auto _ = this->use_routes(routers).start<MainPage>();
        }
    };
}

auto main() -> int {
    const nandina::app::WindowConfig window_config{
        .title = "01_hello_nandina",
        .width = 640,
        .height = 480
    };

    auto config = nandina::app::NanApplicationConfig{
        .application_id = "com.nandina.example.hello_window",
    };
    nandina::app::NanApplication application{config};
    MainWindow main_window{application, window_config};

    application.run(main_window);
}
