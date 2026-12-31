#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_page.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/foundation/nan_logger.hpp>
#include <nandina/reactive/batch.hpp>
#include <nandina/widget/controls.hpp>

#include <string>
#include <utility>

using namespace nandina;

namespace {
    class MainPage : public app::Page<> {
    public:
        [[nodiscard]] auto build(app::PageContext &context) -> widget::View override;
    };

    class MainWindow : public app::NanWindow {
    public:
        MainWindow(app::NanApplication &app, const app::WindowConfig &config)
            : NanWindow(app, config) {
        }

    protected:
        void on_setup() override;
    };
} // namespace

auto main() -> int {
    app::NanApplication app;
    const app::WindowConfig config{
        .title = "06_signal_system",
        .width = 600,
        .height = 450,
    };

    MainWindow window{app, config};
    return app.run(window);
}

namespace {
    auto MainPage::build(app::PageContext &context) -> widget::View {
        const auto ui = context.ui();

        // 1. 页面级源状态
        auto &value = ui.signal<int>(114);
        auto &locked = ui.signal_value(false);

        // 2. 惰性派生值：文本与按钮风格
        auto &text_value = ui.computed([&value] {
            return std::to_string(value.get());
        });
        auto &button_treatment = ui.computed([&locked] {
            return locked.get()
                       ? theme::ButtonTreatment::ghost
                       : theme::ButtonTreatment::filled;
        });

        // 3. 副作用观测：get() 追踪 value 变化，peek() 读取 locked 但不订阅它
        ui.effect([&value, &locked] {
            nandina::log::info("counter value={} (locked={})", value.get(), locked.peek());
        });

        // 4. 展示区：直接绑定派生文本
        auto label = ui.make<widget::Label>()
                .text(text_value)
                .font_size(28)
                .width(scene::fill)
                .height(scene::fill)
                .text_align(theme::TextAlign::center)
                .text_vertical_align(theme::TextVerticalAlign::center);

        auto label_container = ui.make<widget::Card>()
                .child(label)
                .width(scene::fill)
                .height(65);

        // 5. 增减按钮区：演示 set() 与 update()，并直接绑定 disabled 与 treatment
        auto decrease_button_1 = ui.make<widget::Button>("-1")
                .disabled(locked)
                .treatment(button_treatment)
                .on_click([&value] {
                    value.set(value.get() - 1);
                });

        auto increase_button_1 = ui.make<widget::Button>("+1")
                .disabled(locked)
                .treatment(button_treatment)
                .on_click([&value] {
                    value.set(value.get() + 1);
                });

        auto decrease_button_5 = ui.make<widget::Button>("-5")
                .disabled(locked)
                .treatment(button_treatment)
                .on_click([&value] {
                    value.update([](int &number) {
                        number -= 5;
                    });
                });

        auto increase_button_5 = ui.make<widget::Button>("+5")
                .disabled(locked)
                .treatment(button_treatment)
                .on_click([&value] {
                    value.update([](int &number) {
                        number += 5;
                    });
                });

        auto button_grid = ui.grid(2)
                .width(240)
                .gap(12)
                .children(decrease_button_1, increase_button_1, decrease_button_5, increase_button_5);

        // 6. 底栏按钮：只修改状态本身，完全不持有其他控件指针
        auto ok_button = ui.make<widget::Button>("OK")
                .disabled(locked)
                .on_click([&locked] {
                    locked.set(true);
                });

        auto reset_button = ui.make<widget::Button>("Reset")
                .on_click([&graph = ui.graph(), &locked, &value] {
                    reactive::batch(graph, [&] {
                        locked.set(false);
                        value.set(114);
                    });
                });

        auto bottom_bar = ui.row(
                    ok_button,
                    ui.expanded(),
                    reset_button
                )
                .width(scene::fill)
                .cross_alignment(widget::LayoutAlignment::center);

        auto main_container = ui.column(
                    ui.expanded(),
                    label_container,
                    button_grid,
                    ui.expanded(),
                    bottom_bar
                )
                .width(scene::fill)
                .height(scene::fill)
                .cross_alignment(widget::LayoutAlignment::center)
                .gap(20);

        return ui.padding(foundation::NanInsets::all(16), main_container).build();
    }

    void MainWindow::on_setup() {
        app::Routes routes{};
        routes.add<MainPage>();

        auto &router = this->use_routes(std::move(routes));
        const auto &_ = router.start<MainPage>();
    }
} // namespace
