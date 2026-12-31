#include "app_store.hpp"
#include "main_window.hpp"

#include <nandina/app/nan_application.hpp>
#include <nandina/app/window_config.hpp>

auto main() -> int {
    using namespace nandina;

    app::NanApplication app;
    auto& store = app.use_store<account_portal::AppStore>();

    account_portal::MainWindow window{
        app,
        store,
        app::WindowConfig{
            .title = "07_page_and_navigation",
            .width = 960,
            .height = 640,
        },
    };
    return app.run(window);
}
