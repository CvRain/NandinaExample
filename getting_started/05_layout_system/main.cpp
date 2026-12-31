#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_page.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/widget/controls.hpp>

#include <utility>

using namespace nandina;

namespace {
    class MainPage : public app::Page<> {
    public:
        [[nodiscard]] auto build(app::PageContext& context) -> widget::View override;
    };

    class MainWindow : public app::NanWindow {
    public:
        MainWindow(app::NanApplication& app, const app::WindowConfig& config)
            : NanWindow(app, config) {}

    protected:
        void on_setup() override;
    };
} // namespace

auto main() -> int {
    app::NanApplication app;
    const app::WindowConfig config{
        .title = "05_layout_system",
        .width = 600,
        .height = 450,
    };

    MainWindow window{app, config};
    return app.run(window);
}

namespace {
    auto MainPage::build(app::PageContext& context) -> widget::View {
        const auto ui = context.ui();

        auto label = ui.make<widget::Label>("114")
            .font_size(28)
            .width(scene::fill)
            .height(scene::fill)
            .text_align(theme::TextAlign::center)
            .text_vertical_align(theme::TextVerticalAlign::center);

        auto label_container = ui.make<widget::Card>()
            .child(label)
            .width(scene::fill)
            .height(65);

        auto decrease_button_1 = ui.make<widget::Button>("-1");
        auto increase_button_1 = ui.make<widget::Button>("+1");
        auto decrease_button_5 = ui.make<widget::Button>("-5");
        auto increase_button_5 = ui.make<widget::Button>("+5");

        auto button_grid = ui.grid(2)
            .width(240)
            .gap(12)
            .children(decrease_button_1, increase_button_1, decrease_button_5, increase_button_5);

        auto bottom_bar = ui.row(
                ui.make<widget::Button>("Ok"),
                ui.expanded(),
                ui.make<widget::Button>("Reset")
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

        auto& router = this->use_routes(std::move(routes));
        const auto& _ = router.start<MainPage>();
    }
} // namespace
