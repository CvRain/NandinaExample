#include "app_store.hpp"
#include "main_window.hpp"
#include "pages/home_page.hpp"
#include "pages/login_page.hpp"
#include "pages/profile_page.hpp"
#include "pages/user_detail_page.hpp"

#include <nandina/app/nan_application.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace {
    class TestWindow final : public account_portal::MainWindow {
    public:
        using MainWindow::MainWindow;
        using MainWindow::on_setup;
    };
} // namespace

auto main() -> int {
    using namespace nandina;

    app::NanApplication application{
        app::NanApplicationConfig{.default_font_policy = app::DefaultFontPolicy::legacy_builtin}
    };
    auto& store = application.use_store<account_portal::AppStore>();

    TestWindow window{application, store, {}};
    window.on_setup();

    auto* router = window.router();
    if (router == nullptr) {
        std::cerr << "Router was not configured\n";
        return 1;
    }

    auto pump = [&] {
        for (int i = 0; i < 4; ++i) {
            (void)application.dispatcher().drain();
            auto& tree = window.scene_tree();
            (void)tree.layout_root(foundation::NanSize{960.0F, 640.0F});
            (void)tree.flush_post_layout_actions();
        }
    };

    // 1. Startup route and modular nav_sections metadata.
    if (!router->is_current(app::page_key<account_portal::HomePage>())
        || router->current_address() != "home")
    {
        std::cerr << "Expected HomePage at startup\n";
        return 1;
    }

    const auto sections = router->routes().nav_sections();
    if (sections.size() != 2 || sections[0].group != "常规" || sections[0].entries.size() != 2
        || sections[1].group != "账号中心" || sections[1].entries.size() != 1)
    {
        std::cerr << "Unexpected nav_sections grouping\n";
        return 1;
    }

    // 2. Non-default-constructible param page rejects parameterless navigate_to().
    const auto nav = router->navigation();
    const auto missing_params = nav.navigate_to(app::page_key<account_portal::UserDetailPage>());
    if (missing_params.has_value()
        || missing_params.error() != app::NavigationError::requires_params)
    {
        std::cerr << "Expected requires_params error for UserDetailPage\n";
        return 1;
    }

    // 3. Protected ProfilePage redirects unauthenticated visitor to LoginPage.
    if (!nav.navigate<account_portal::ProfilePage>()) {
        std::cerr << "Failed to submit navigation to ProfilePage\n";
        return 1;
    }
    pump();
    if (!router->is_current(app::page_key<account_portal::LoginPage>())
        || router->current_address() != "auth/login")
    {
        std::cerr << "Expected unauthenticated ProfilePage visit to redirect to LoginPage\n";
        return 1;
    }

    // 4. Invalid credentials are rejected; valid credentials update AppStore and allow ProfilePage.
    if (store.sign_in("alice", "wrong") || store.logged_in.peek()) {
        std::cerr << "Invalid password should fail sign_in\n";
        return 1;
    }
    if (!store.sign_in("alice", "123456") || !store.logged_in.peek()
        || store.display_name.peek() != "Alice Chen" || store.login_count.peek() != 1)
    {
        std::cerr << "Valid sign_in should populate AppStore\n";
        return 1;
    }

    std::vector<std::string> deferred_labels;
    router->set_page_timing_sink([&deferred_labels](const app::PageTimingEvent& event) {
        if (event.kind == app::PageTimingKind::deferred_section && event.succeeded) {
            deferred_labels.push_back(event.section_label);
        }
    });

    if (!nav.navigate<account_portal::ProfilePage>()) {
        std::cerr << "Failed to navigate to ProfilePage after sign_in\n";
        return 1;
    }
    pump();
    if (!router->is_current(app::page_key<account_portal::ProfilePage>())
        || router->current_address() != "account/profile")
    {
        std::cerr << "Expected authenticated user to land on ProfilePage\n";
        return 1;
    }
    if (deferred_labels.size() != 1 || deferred_labels.front() != "profile.activity") {
        std::cerr << "Expected ProfilePage deferred section 'profile.activity' to mount\n";
        return 1;
    }

    // 5. Strongly-typed parameter route succeeds when params are provided.
    if (!nav.navigate<account_portal::UserDetailPage>(account_portal::UserDetailParams{
            .section = "permissions",
            .username = "alice",
            .role = "平台架构师",
        }))
    {
        std::cerr << "Failed to navigate to UserDetailPage with params\n";
        return 1;
    }
    pump();
    if (!router->is_current(app::page_key<account_portal::UserDetailPage>())
        || router->current_address() != "account/detail")
    {
        std::cerr << "Expected UserDetailPage after param navigation\n";
        return 1;
    }

    // 6. After sign_out, protected detail route redirects back to LoginPage.
    store.sign_out();
    if (store.logged_in.peek()) {
        std::cerr << "sign_out should clear logged_in\n";
        return 1;
    }
    if (!nav.navigate<account_portal::UserDetailPage>(account_portal::UserDetailParams{
            .section = "security",
            .username = "alice",
            .role = "平台架构师",
        }))
    {
        std::cerr << "Failed to submit post-logout UserDetailPage navigation\n";
        return 1;
    }
    pump();
    if (!router->is_current(app::page_key<account_portal::LoginPage>())) {
        std::cerr << "Expected post-logout protected route to redirect to LoginPage\n";
        return 1;
    }

    return 0;
}
