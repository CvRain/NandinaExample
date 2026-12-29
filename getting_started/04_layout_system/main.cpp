#include <nandina/app/nan_application.hpp>
#include <nandina/app/nan_window.hpp>
#include <nandina/widget/controls.hpp>

#include <stdexcept>
#include <utility>

using namespace nandina;

namespace {
    class FirstPage final : public app::Page<> {
    public:
        [[nodiscard]] auto build(app::PageContext &context) -> widget::View override {
            const auto &ui = context.ui();
            return ui.center(ui.make<widget::Label>("Hello world!")).build();
        }
    };

    class MainWindow final : public app::NanWindow {
    public:
        using NanWindow::NanWindow;

    protected:
        void on_setup() override {
            app::Routes routes;
            routes.add<FirstPage>();

            auto &router = use_routes(std::move(routes));
            if (!router.start<FirstPage>()) {
                throw std::runtime_error("04_layout_system: failed to start the first page");
            }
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

    return application.run(main_window);
}
