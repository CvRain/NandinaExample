#include "../examples/02_hello_window/main_window.hpp"

#include <iostream>

namespace {
    // 只挂载示例自己的路由和控件树，不打开平台窗口。
    class TestWindow final : public hello_window::MainWindow {
    public:
        using MainWindow::MainWindow;
        using MainWindow::on_setup;
    };
}

auto main() -> int {
    using namespace nandina;
    app::NanApplication application{
        app::NanApplicationConfig{.default_font_policy = app::DefaultFontPolicy::legacy_builtin}
    };
    TestWindow window{application, {}};
    window.on_setup();
    auto* router = window.router();
    if (!router || !router->is_current(app::page_key<hello_window::ImperativePage>())) {
        std::cerr << "Expected the imperative page at startup\n";
        return 1;
    }

    auto activate = [&](foundation::LogicalKey key) {
        auto& tree = window.scene_tree();
        (void)tree.layout_root(foundation::NanSize{640, 480});
        (void)tree.flush_post_layout_actions();
        tree.dispatch_key(scene::KeyEvent{key, scene::KeyEvent::Action::press});
        (void)application.dispatcher().drain();
    };

    activate(foundation::LogicalKey::enter);
    if (!router->is_current(app::page_key<hello_window::DeclarativePage>())) {
        std::cerr << "Enter did not open the DSL page\n";
        return 1;
    }
    activate(foundation::LogicalKey::space);
    if (!router->is_current(app::page_key<hello_window::ImperativePage>())) {
        std::cerr << "Space did not return to the imperative page\n";
        return 1;
    }
    return 0;
}
