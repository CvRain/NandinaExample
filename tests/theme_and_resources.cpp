#include "app_store.hpp"
#include "main_window.hpp"
#include "pages/profile_page.hpp"
#include "pages/user_detail_page.hpp"

#include <nandina/app/nan_application.hpp>
#include <nandina/resource/resource.hpp>
#include <nandina/theme/builtin_themes.hpp>
#include <nandina/theme/font_request.hpp>

#include <iostream>
#include <string>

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

    // 1. Mount local Chapter 8 assets directory and verify images + font are discoverable.
    const auto mounted = application.mount_directory(NANDINA_EXAMPLE_ASSETS_DIR, "assets");
    if (!mounted) {
        std::cerr << "Failed to mount Chapter 8 assets: " << mounted.error().message << '\n';
        return 1;
    }

    const auto alice_avatar = application.resources().require(
        resource::ResourceKey("assets/avator.jpg")
    );
    const auto bob_avatar = application.resources().require(
        resource::ResourceKey("assets/avator2.png")
    );
    const auto mono_font = application.resources().require(
        resource::ResourceKey("assets/fonts/jetbrains-mono-regular.ttf")
    );
    if (!alice_avatar || alice_avatar->resource->media_type() != "image/jpeg"
        || !bob_avatar || bob_avatar->resource->media_type() != "image/png"
        || !mono_font || mono_font->resource->media_type() != "font/ttf")
    {
        std::cerr << "Mounted assets missing expected image/font resources\n";
        return 1;
    }

    // 2. Verify image decoder can decode both avatar assets cleanly.
    const auto decoder = application.image_decoder();
    if (!decoder
        || !decoder->decode_memory(
               alice_avatar->resource->bytes(),
               alice_avatar->resource->media_type()
           ).valid()
        || !decoder->decode_memory(
               bob_avatar->resource->bytes(),
               bob_avatar->resource->media_type()
           ).valid())
    {
        std::cerr << "Image decoder failed to decode avatar resources\n";
        return 1;
    }

    // 3. Register demo monospace font family.
    const auto registered = application.register_font_family(theme::FontFamilyDeclaration{
        .family = resource::ResourceKey(std::string(account_portal::kDemoMonoFontFamily)),
        .faces = {
            theme::FontFaceDeclaration{
                .resource = resource::ResourceKey("assets/fonts/jetbrains-mono-regular.ttf"),
                .weight = 400,
                .slant = theme::FontSlant::normal,
            },
        },
    });
    if (!registered) {
        std::cerr << "Failed to register demo font family: " << registered.error() << '\n';
        return 1;
    }

    // 4. Verify high-level ThemeManager family & appearance switching.
    auto& themes = application.theme_manager();
    if (themes.catalog().paired_families().size() < 4) {
        std::cerr << "Expected at least 4 built-in paired theme families\n";
        return 1;
    }
    if (!themes.select_family(theme::BuiltInFamily::butter)
        || themes.active_family_id() != theme::builtin_family_id(theme::BuiltInFamily::butter))
    {
        std::cerr << "Failed to select BuiltInFamily::butter\n";
        return 1;
    }
    if (!themes.set_appearance_preference(theme::ThemePreference::dark) || !themes.is_dark()) {
        std::cerr << "Failed to switch appearance preference to dark\n";
        return 1;
    }

    // 5. Verify Alice vs Bob sign-in updates current_avatar and ProfilePage/UserDetailPage layout cleanly.
    auto& store = application.use_store<account_portal::AppStore>();
    TestWindow window{application, store, {}};
    window.on_setup();

    auto* router = window.router();
    auto pump = [&] {
        for (int i = 0; i < 4; ++i) {
            (void)application.dispatcher().drain();
            auto& tree = window.scene_tree();
            (void)tree.layout_root(foundation::NanSize{960.0F, 640.0F});
            (void)tree.flush_post_layout_actions();
        }
    };

    if (!store.sign_in("alice", "123456")
        || store.current_avatar.peek() != "res://assets/avator.jpg")
    {
        std::cerr << "Expected alice avatar to be res://assets/avator.jpg\n";
        return 1;
    }
    (void)router->navigation().navigate<account_portal::ProfilePage>();
    pump();

    (void)router->navigation().navigate<account_portal::UserDetailPage>(
        account_portal::UserDetailParams{
            .section = "permissions",
            .username = "alice",
            .role = "平台架构师",
        }
    );
    pump();

    if (!store.sign_in("bob", "123456")
        || store.current_avatar.peek() != "res://assets/avator2.png")
    {
        std::cerr << "Expected bob avatar to be res://assets/avator2.png\n";
        return 1;
    }
    (void)router->navigation().navigate<account_portal::ProfilePage>();
    pump();

    store.sign_out();
    if (!store.current_avatar.peek().empty()) {
        std::cerr << "Expected sign_out to clear current_avatar\n";
        return 1;
    }

    return 0;
}
