#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/widget/controls.hpp>

using namespace nandina;

namespace {
    class FirstPage final: public app::Page<> {
    public:
        [[nodiscard]] auto build(app::PageContext &context) -> widget::View override {
            const auto& ui = context.ui();
            return ui.center(ui.make<widget::Label>("Hello world!")).build();
        }
    };

    class MainWindow final : public app::NanWindow {
    public:
        MainWindow(app::NanApplication &app, const app::WindowConfig &config)
            : NanWindow(app, config) {

            app::Routes routers;
            routers.add<FirstPage>();

            auto& router = this->use_routes(routers);
            const auto& _ = router.start<FirstPage>();
        }
    };
}


int main() {
    app::NanApplication application;

    const app::WindowConfig windowConfig{
        .title = "04_layout_system",
        .width = 600,
        .height = 800
    };

    MainWindow main_window{application, windowConfig};

    application.run(main_window);
}
