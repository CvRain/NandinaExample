#pragma once

#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/foundation/nan_logger.hpp>
#include <nandina/widget/controls.hpp>

#include <stdexcept>
#include <utility>

namespace hello_window {
    namespace app = nandina::app;
    namespace widget = nandina::widget;

    class DeclarativePage final : public app::Page<> {
    public:
        [[nodiscard]] auto build(app::PageContext& context) -> widget::View override;
    };

    class ImperativePage final : public app::Page<> {
    public:
        [[nodiscard]] auto build(app::PageContext& context) -> widget::View override {
            const auto ui = context.ui();

            // 命令式写法先构建控件，再设置属性并把控件放进容器。
            const auto label = ui.make<widget::Label>().build();
            label->set_text("Imperative UI");
            label->set_font_size(20);

            const auto button = ui.make<widget::Button>().build();
            button->set_text("Show declarative UI");
            button->set_treatment(nandina::theme::ButtonTreatment::outlined);
            // 回调在 build 返回后才执行，只按值保留导航句柄。
            button->set_on_click([nav = context.navigation()] {
                if (!nav.navigate<DeclarativePage>()) {
                    nandina::log::error("Could not open the declarative page");
                }
            });

            const auto layout = ui.column().build();
            layout->set_cross_alignment(widget::LayoutAlignment::center);
            layout->set_gap(10);
            layout->add(label).add(button);

            const auto center = ui.center().build();
            center->set_child(layout);
            return center;
        }
    };

    inline auto DeclarativePage::build(app::PageContext& context) -> widget::View {
        const auto ui = context.ui();

        // 声明式写法用构建器组合相同的控件树。
        const auto label = ui.make<widget::Label>("Declarative UI").font_size(20);
        const auto button = ui.make<widget::Button>("Show imperative UI")
                                .treatment(nandina::theme::ButtonTreatment::outlined)
                                .on_click([nav = context.navigation()] {
                                    if (!nav.navigate<ImperativePage>()) {
                                        nandina::log::error("Could not open the imperative page");
                                    }
                                });
        const auto layout = ui.column(label, button)
                                .cross_alignment(widget::LayoutAlignment::center)
                                .gap(10);
        return ui.center(layout).build();
    }

    class MainWindow : public app::NanWindow {
    public:
        using NanWindow::NanWindow;

    protected:
        void on_setup() override {
            app::Routes routes;
            routes.add<ImperativePage>({
                .address = "hello_window::main", .title = "Imperative UI",
            });
            routes.add<DeclarativePage>({
                .address = "hello_window::dsl", .title = "Declarative UI",
            });

            auto& router = use_routes(std::move(routes));
            if (!router.start<ImperativePage>()) {
                throw std::runtime_error("02_hello_window: failed to start the first page");
            }
        }
    };
}
