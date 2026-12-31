#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_page.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/widget/controls.hpp>

using namespace nandina;

namespace {
    class MainPage : public app::Page<> {
    public:
        [[nodiscard]] auto build(app::PageContext &context) -> widget::View override;
    };

    class SecondPage : public app::Page<> {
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
}

auto main() -> int {
    app::NanApplication application;
    MainWindow main_window{
        application, app::WindowConfig{
            .title = "04 more complete window",
            .width = 800,
            .height = 600,
        }
    };
    return application.run(main_window);
}

namespace {
    auto MainPage::build(app::PageContext &context) -> widget::View {
        const auto ui = context.ui();
        const auto nav = context.navigation();
        return ui.center(
            ui.make<widget::Button>("04 more complete window")
            .font_size(28)
            .on_click([nav] {
                const auto &_ = nav.navigate<SecondPage>();
            })
        ).build();
    }

    auto SecondPage::build(app::PageContext &context) -> widget::View {
        const auto ui = context.ui();

        return ui.center(
            ui.make<widget::Label>("another page").font_size(28)
        ).build();
    }

    void MainWindow::on_setup() {
        auto routes = app::Routes{};
        routes.add<MainPage>(app::RouteOptions{.address = "page::main", .title = "MainPage"});
        routes.add<SecondPage>(app::RouteOptions{.address = "page::second", .title = "SecondPage"});

        auto &router = this->use_routes(routes);
        const auto &_ = router.start<MainPage>();
    }
}
